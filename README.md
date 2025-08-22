# AegisCompress

Um aplicativo GNOME nativo para compressão, descompressão e benchmark de métodos de compressão.

## Características

- **Interface nativa GNOME**: Desenvolvido com GTK4 e libadwaita para integração perfeita
- **Drag & Drop**: Interface intuitiva para arrastar e soltar arquivos
- **Múltiplos formatos**: Suporte a ZIP, TAR.GZ, TAR.XZ e ZSTD
- **Benchmark automático**: Compare diferentes métodos de compressão
- **Operação local**: Tudo roda no seu sistema, sem dependências de rede
- **Exportação de relatórios**: Resultados em CSV e JSON

## Formatos Suportados

### MVP (Versão 1.0)
- **ZIP**: Formato universal e amplamente compatível
- **TAR.GZ**: Arquivo TAR comprimido com Gzip
- **TAR.XZ**: Arquivo TAR comprimido com XZ (alta compressão)
- **ZSTD**: Compressão moderna com excelente equilíbrio velocidade/tamanho

### Planejado (Versões futuras)
- **7Z**: Formato 7-Zip (dependente de licenciamento)
- **RAR**: Formato WinRAR (dependente de disponibilidade)

## Instalação

### Dependências de Sistema

#### Ubuntu/Debian
```bash
sudo apt install build-essential meson ninja-build
sudo apt install libgtk-4-dev libadwaita-1-dev 
sudo apt install libjson-glib-dev gettext
sudo apt install zip unzip tar xz-utils zstd
```

#### Fedora
```bash
sudo dnf install gcc meson ninja-build
sudo dnf install gtk4-devel libadwaita-devel
sudo dnf install json-glib-devel gettext
sudo dnf install zip unzip tar xz zstd
```

#### Arch Linux
```bash
sudo pacman -S base-devel meson ninja
sudo pacman -S gtk4 libadwaita
sudo pacman -S json-glib gettext
sudo pacman -S zip unzip tar xz zstd
```

### Compilação

```bash
# Clonar o repositório
git clone https://github.com/aegiscompress/aegiscompress.git
cd aegiscompress

# Configurar build
meson setup build

# Compilar
ninja -C build

# Instalar (opcional)
sudo ninja -C build install
```

### Execução

```bash
# Executar diretamente da pasta build
./build/src/aegiscompress

# Ou se instalado no sistema
aegiscompress
```

## Uso

### Compressão
1. Arraste arquivos ou pastas para a área central
2. Escolha "Comprimir" no modo de operação
3. Selecione o formato desejado (ZIP, TAR.GZ, TAR.XZ, ZSTD)
4. Ajuste o nível de compressão se necessário
5. Escolha o diretório de saída
6. Clique em "Iniciar"

### Descompressão
1. Arraste um arquivo comprimido para a área central
2. Escolha "Descomprimir" no modo de operação
3. Visualize o conteúdo do arquivo (com proteção contra path traversal)
4. Escolha o diretório de destino
5. Clique em "Iniciar"

### Benchmark
1. Arraste arquivos ou pastas para a área central
2. Escolha "Benchmark" no modo de operação
3. Escolha o diretório de saída para arquivos temporários
4. Clique em "Iniciar"
5. Veja os resultados com ranking automático:
   - **Menor tamanho**: Melhor compressão
   - **Mais rápido**: Menor tempo de processamento
   - **Melhor equilíbrio**: Balanço entre tamanho e velocidade

### Exportação de Relatórios
- **CSV**: Para análise em planilhas
- **JSON**: Para processamento programático
- Contém todos os dados exibidos na interface

## Configurações

Acesse as preferências através do menu principal:

- **Diretório padrão**: Local onde salvar arquivos por padrão
- **Nível de compressão**: Valor padrão (1=rápido, 9=máximo)
- **Threads**: Número de threads para compressão paralela
- **Limpeza automática**: Dias antes de limpar arquivos temporários
- **Formatos ativos**: Habilitar/desabilitar formatos específicos

## Arquitetura

### Componentes Principais

- **aegis-application**: Aplicação principal e gerenciamento de estado
- **aegis-window**: Interface principal com drag & drop
- **aegis-compression**: Motor de compressão usando ferramentas do sistema
- **aegis-decompression**: Motor de descompressão com validação de segurança
- **aegis-benchmark**: Sistema de benchmark e comparação
- **aegis-preferences**: Janela de configurações com GSettings
- **aegis-utils**: Utilitários compartilhados e formatação

### Segurança

- **Path Traversal Protection**: Validação rigorosa de caminhos durante descompressão
- **Execução em Sandboxes**: Processos separados para operações de compressão
- **Validação de Entrada**: Verificação de tipos de arquivo e limites
- **Limpeza Automática**: Remoção de arquivos temporários

### Performance

- **Processamento Assíncrono**: Interface responsiva durante operações
- **Threads Configuráveis**: Aproveitamento de CPUs multi-core
- **Execução Separada**: Não bloqueia a interface principal
- **Benchmarks Sequenciais**: Evita competição de recursos

## Desenvolvimento

### Estrutura do Projeto

```
AegisCompress/
├── src/                    # Código fonte C
├── data/                   # Recursos, UI e configurações
│   ├── ui/                # Arquivos de interface Glade
│   └── style/             # Folhas de estilo CSS
├── po/                    # Traduções
└── build/                 # Arquivos de compilação
```

### Contribuindo

1. Fork o projeto
2. Crie uma branch para sua feature (`git checkout -b feature/nova-feature`)
3. Commit suas mudanças (`git commit -am 'Adiciona nova feature'`)
4. Push para a branch (`git push origin feature/nova-feature`)
5. Abra um Pull Request

### Testes

```bash
# Executar testes (quando implementados)
ninja -C build test

# Verificar linting
ninja -C build lint
```

## Roadmap

### Versão 1.0 (MVP)
- [x] Interface básica com GTK4/libadwaita
- [x] Suporte a ZIP, TAR.GZ, TAR.XZ, ZSTD
- [x] Drag & drop para arquivos
- [x] Sistema de benchmark básico
- [x] Exportação CSV/JSON
- [x] Configurações com GSettings

### Versão 1.1
- [ ] Melhorias no parsing de saída dos compressores
- [ ] Indicadores de progresso mais precisos
- [ ] Preview de conteúdo de arquivos
- [ ] Histórico de operações

### Versão 1.2
- [ ] Suporte a 7Z (se disponível)
- [ ] Presets por tipo de conteúdo
- [ ] Compressão paralela de múltiplos arquivos
- [ ] Integração com Nautilus

### Versão 2.0
- [ ] Suporte a RAR (se disponível)
- [ ] Dicionários personalizados para ZSTD
- [ ] Interface para treinamento de modelos
- [ ] Comparação histórica de benchmarks

## Licença

GPL-3.0-or-later - Veja o arquivo LICENSE para detalhes.

## Créditos

Desenvolvido para o ecossistema GNOME usando:
- GTK4
- libadwaita  
- GLib/GIO
- Meson build system

Ferramentas de compressão:
- Info-ZIP (zip/unzip)
- GNU tar
- XZ Utils
- Zstandard (zstd)
