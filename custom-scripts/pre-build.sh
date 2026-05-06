#!/bin/sh

# Cria o caminho de pastas caso elas não existam (essencial após o make clean)
mkdir -p $BASE_DIR/target/etc/init.d

# Agora sim, copia o arquivo
cp $BASE_DIR/../custom-scripts/S41network-config $BASE_DIR/target/etc/init.d
chmod +x $BASE_DIR/target/etc/init.d/S41network-config