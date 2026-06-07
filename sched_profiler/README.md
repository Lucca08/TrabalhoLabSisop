# sched_profiler

Esqueleto do programa `sched_profiler` para o trabalho de Sistemas Operacionais.

Uso básico:

```
make
./sched_profiler --buffer 10000 --threads 4 --policy RR
```

Parâmetros:
- `--buffer N` : tamanho do buffer compartilhado (default 10000)
- `--threads N`: número de threads (default 4)
- `--policy NAME`: política de escalonamento (OTHER, FIFO, RR, IDLE, LOW_IDLE)
- `--time S`: tempo de execução em segundos (opcional)

O programa cria N threads, cada uma escreve um caractere distinto no buffer compartilhado até preenchê-lo. Ao final imprime o buffer, um resumo compressado (runs de caracteres consecutivos) e um contador de escritas por thread.

Observações:
- `SCHED_LOW_IDLE` pode não existir no kernel do host; o programa tenta detectar e emitir aviso.
- Para análise fina de escalonamento, capture `sched_switch` com `trace-cmd` e visualize com `kernelshark`.

Arquivos auxiliares criados:
- `scripts/trace_target_record.sh` : gravar trace no target (/root/trace.dat)
- `scripts/fetch_trace.sh` : copiar `/root/trace.dat` da imagem `rootfs.ext2` para o host
- `tools/parse_sched_switch.py` : parsear `trace-cmd report` e contar `sched_switch` por PID (usa `/root/pid_map.txt` para mapear PID->char)

Rodando no QEMU:

- Recomendo gerar um binário estático para evitar dependências: `make static`.
- Copie o binário e o helper de trace para o `rootfs_overlay` usando o script:

```
cd sched_profiler
make static
./scripts/install_to_rootfs_overlay.sh
```

- Recompile a imagem com Buildroot (a partir do diretório raiz do workspace):

```
make
```

- Inicie o QEMU com N CPUs (ex.: 1 ou 4):

```
./sched_profiler/scripts/run_qemu_with_smp.sh 1
```

No target (dentro do sistema emulado):

- Rode o gravador de trace (duração em segundos opcional):

```
/root/trace_target_record.sh 10
# ou
/root/trace_target_record.sh
```

- Execute o `sched_profiler` normalmente (ele escreverá `/root/pid_map.txt` com PID->caractere):

```
/usr/bin/sched_profiler --buffer 10000 --threads 4 --policy RR
```

No host, para recuperar o trace e o pid_map e analisar:

```
./sched_profiler/scripts/fetch_trace.sh ./output/images/rootfs.ext2 ./trace.dat
# isso também copiará ./pid_map.txt quando disponível
trace-cmd report -i ./trace.dat > trace_report.txt
python3 tools/parse_sched_switch.py ./trace.dat ./pid_map.txt
```

Depois isso, abra o `trace.dat` com o `kernelshark` no host:

```
kernelshark trace.dat
```

Depois disso, dentro do sistema emulado execute o binário em `/usr/bin/sched_profiler` com `taskset` se quiser fixar em um core host.
