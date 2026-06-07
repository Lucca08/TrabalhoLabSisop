/* sched_profiler.c
 * Esqueleto de `sched_profiler` para o trabalho de Sistemas Operacionais.
 * Parâmetros: --buffer N --threads N --policy NAME [--time T]
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>
#include <unistd.h>
#include <sched.h>
#include <time.h>
#include <semaphore.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/syscall.h>

#ifndef RUSAGE_THREAD
#define RUSAGE_THREAD 1
#endif

static char *global_buf = NULL;
static size_t buf_size = 0;
static size_t buf_ptr = 0;
static sem_t buf_sem; /* semáforo binário para sincronizar acesso ao buffer */

struct tinfo {
    int id;
    char ch;
    pthread_t thr;
    unsigned long writes;
    unsigned long ctx_switches;
    pid_t tid;
    int policy;
    int prio;
};

static void *thread_fn(void *arg)
{
    struct tinfo *ti = arg;

    /* try to set thread scheduling policy/priority if requested */
    if (ti->policy != -1) {
        struct sched_param sp = { .sched_priority = ti->prio };
        if (pthread_setschedparam(pthread_self(), ti->policy, &sp) != 0) {
            fprintf(stderr, "thread %d: pthread_setschedparam failed: %s\n", ti->id, strerror(errno));
        }
    }

    /* registrar TID (LWP) para correlação com trace */
    ti->tid = (pid_t)syscall(SYS_gettid);

    while (1) {
        sem_wait(&buf_sem);
        if (buf_ptr >= buf_size) {
            sem_post(&buf_sem);
            break;
        }
        global_buf[buf_ptr++] = ti->ch;
        ti->writes++;
        sem_post(&buf_sem);
        /* yield to increase chance of preemption */
        sched_yield();
    }

    /* Ao terminar, capturar contadores de context switch desta thread */
    struct rusage ru;
    if (getrusage(RUSAGE_THREAD, &ru) == 0) {
        ti->ctx_switches = (unsigned long)ru.ru_nvcsw + (unsigned long)ru.ru_nivcsw;
    } else {
        ti->ctx_switches = 0;
    }

    return NULL;
}

static void print_usage(const char *pname)
{
    printf("Usage: %s [--buffer N] [--threads N] [--policy NAME] [--time S]\n", pname);
    printf("Policies: OTHER, FIFO, RR, IDLE, LOW_IDLE (if available)\n");
}

int main(int argc, char **argv)
{
    size_t threads = 4;
    buf_size = 10000;
    const char *policy_name = "OTHER";
    int run_time = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--buffer") == 0 && i+1 < argc) {
            buf_size = strtoul(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--threads") == 0 && i+1 < argc) {
            threads = strtoul(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--policy") == 0 && i+1 < argc) {
            policy_name = argv[++i];
        } else if (strcmp(argv[i], "--time") == 0 && i+1 < argc) {
            run_time = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown arg: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if (threads == 0) threads = 1;

    global_buf = calloc(buf_size + 1, 1);
    if (!global_buf) {
        perror("calloc");
        return 1;
    }

    struct tinfo *tinfos = calloc(threads, sizeof(*tinfos));
    if (!tinfos) {
        perror("calloc tinfos");
        free(global_buf);
        return 1;
    }

    int policy = -1;
    int prio = 0;
    if (strcasecmp(policy_name, "OTHER") == 0) {
        policy = SCHED_OTHER;
    } else if (strcasecmp(policy_name, "FIFO") == 0) {
        policy = SCHED_FIFO; prio = 1;
    } else if (strcasecmp(policy_name, "RR") == 0) {
        policy = SCHED_RR; prio = 1;
    } else if (strcasecmp(policy_name, "IDLE") == 0) {
#ifdef SCHED_IDLE
        policy = SCHED_IDLE; prio = 0;
#else
        fprintf(stderr, "Warning: SCHED_IDLE not available on this system. Falling back to OTHER.\n");
        policy = SCHED_OTHER;
#endif
    } else if (strcasecmp(policy_name, "LOW_IDLE") == 0) {
#ifdef SCHED_LOW_IDLE
        policy = SCHED_LOW_IDLE; prio = 0;
#else
        fprintf(stderr, "Warning: SCHED_LOW_IDLE not available on this system. Falling back to IDLE/OTHER.\n");
#ifdef SCHED_IDLE
        policy = SCHED_IDLE;
#else
        policy = SCHED_OTHER;
#endif
#endif
    } else {
        fprintf(stderr, "Unknown policy '%s'\n", policy_name);
        print_usage(argv[0]);
        free(tinfos);
        free(global_buf);
        return 1;
    }

    /* spawn threads */
    sem_init(&buf_sem, 0, 1);

    for (size_t i = 0; i < threads; ++i) {
        tinfos[i].id = i;
        tinfos[i].ch = 'A' + (i % 26);
        tinfos[i].writes = 0;
        tinfos[i].ctx_switches = 0;
        tinfos[i].tid = 0;
        tinfos[i].policy = policy;
        tinfos[i].prio = prio;
        if (pthread_create(&tinfos[i].thr, NULL, thread_fn, &tinfos[i]) != 0) {
            perror("pthread_create");
            /* join already created threads */
            for (size_t j = 0; j < i; ++j)
                pthread_join(tinfos[j].thr, NULL);
            free(tinfos);
            free(global_buf);
            return 1;
        }
    }
    /* aguardar até que todos os tids sejam preenchidos (para gerar mapeamento PID->char) */
    {
        int all = 0;
        int checks = 0;
        while (!all && checks < 1000) {
            all = 1;
            for (size_t i = 0; i < threads; ++i) {
                if (tinfos[i].tid == 0) { all = 0; break; }
            }
            if (!all) { usleep(1000); checks++; }
        }
    }

    /* escrever mapeamento PID->char em /root/pid_map.txt (se possível) */
    {
        FILE *fm = fopen("/root/pid_map.txt", "w");
        if (fm) {
            for (size_t i = 0; i < threads; ++i) {
                fprintf(fm, "%d %c\n", (int)tinfos[i].tid, tinfos[i].ch);
            }
            fclose(fm);
        }
    }

    /* optional run time limit (not implemented as interrupt — simple sleep) */
    if (run_time > 0) {
        sleep(run_time);
    }

    for (size_t i = 0; i < threads; ++i) {
        pthread_join(tinfos[i].thr, NULL);
    }

    sem_destroy(&buf_sem);

    /* print buffer (trim trailing zeros) */
    size_t printed = 0;
    for (size_t i = 0; i < buf_size; ++i) {
        if (global_buf[i] == '\0') break;
        putchar(global_buf[i]);
        printed++;
        if ((printed % 80) == 0) putchar('\n');
    }
    if ((printed % 80) != 0) putchar('\n');

    /* pós-processamento: agregação de caracteres consecutivos */
    printf("\nResumo (compressão de execuções):\n");
    if (printed == 0) {
        printf("(buffer vazio)\n");
    } else {
        char last = global_buf[0];
        unsigned long run = 1;
        for (size_t i = 1; i < printed; ++i) {
            if (global_buf[i] == last) run++;
            else {
                putchar(last);
                printf(" = %lu\n", run);
                last = global_buf[i];
                run = 1;
            }
        }
        putchar(last);
        printf(" = %lu\n", run);
    }

    printf("\nContadores por thread:\n");
    for (size_t i = 0; i < threads; ++i) {
        printf("%c (thread %zu) pid=%d writes=%lu, context_switches=%lu\n",
               tinfos[i].ch, i, (int)tinfos[i].tid, tinfos[i].writes, tinfos[i].ctx_switches);
    }

    free(tinfos);
    free(global_buf);
    return 0;
}
