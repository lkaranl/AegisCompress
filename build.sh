#!/bin/bash

# Script de compilação para AegisCompress
# Uso: ./build.sh [clean|install|run]

set -e

# Cores para output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Função para log colorido
log() {
    echo -e "${BLUE}[BUILD]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Verificar dependências
check_dependencies() {
    log "Verificando dependências..."
    
    local missing_deps=()
    
    # Verificar ferramentas de build
    command -v meson >/dev/null 2>&1 || missing_deps+=("meson")
    command -v ninja >/dev/null 2>&1 || missing_deps+=("ninja-build")
    
    # Verificar dependências de desenvolvimento
    pkg-config --exists gtk4 || missing_deps+=("libgtk-4-dev")
    pkg-config --exists libadwaita-1 || missing_deps+=("libadwaita-1-dev")
    pkg-config --exists json-glib-1.0 || missing_deps+=("libjson-glib-dev")
    
    # Verificar ferramentas de compressão
    command -v zip >/dev/null 2>&1 || missing_deps+=("zip")
    command -v unzip >/dev/null 2>&1 || missing_deps+=("unzip")
    command -v tar >/dev/null 2>&1 || missing_deps+=("tar")
    command -v xz >/dev/null 2>&1 || missing_deps+=("xz-utils")
    command -v zstd >/dev/null 2>&1 || missing_deps+=("zstd")
    
    if [ ${#missing_deps[@]} -ne 0 ]; then
        log_error "Dependências ausentes: ${missing_deps[*]}"
        log "Instale com:"
        log "Ubuntu/Debian: sudo apt install ${missing_deps[*]}"
        log "Fedora: sudo dnf install ${missing_deps[*]}"
        log "Arch: sudo pacman -S ${missing_deps[*]}"
        exit 1
    fi
    
    log_success "Todas as dependências estão disponíveis"
}

# Limpar build
clean_build() {
    log "Limpando diretório de build..."
    if [ -d "build" ]; then
        rm -rf build
        log_success "Build limpo"
    else
        log_warning "Diretório build não existe"
    fi
}

# Configurar build
setup_build() {
    log "Configurando build com Meson..."
    
    if [ ! -d "build" ]; then
        meson setup build
        log_success "Build configurado"
    else
        log "Diretório build já existe, reconfigurando..."
        meson setup --reconfigure build
        log_success "Build reconfigurado"
    fi
}

# Compilar
compile() {
    log "Compilando com Ninja..."
    ninja -C build
    log_success "Compilação concluída"
}

# Instalar
install() {
    log "Instalando aplicativo..."
    sudo ninja -C build install
    log_success "Instalação concluída"
    
    # Compilar schemas GSettings
    sudo glib-compile-schemas /usr/local/share/glib-2.0/schemas/
    
    # Atualizar cache de ícones e desktop
    sudo gtk-update-icon-cache -f /usr/local/share/icons/hicolor/ 2>/dev/null || true
    sudo update-desktop-database /usr/local/share/applications/ 2>/dev/null || true
    
    log_success "Sistema atualizado"
}

# Executar
run() {
    log "Executando AegisCompress..."
    if [ -f "build/src/aegiscompress" ]; then
        ./build/src/aegiscompress "$@"
    else
        log_error "Executável não encontrado. Execute ./build.sh primeiro."
        exit 1
    fi
}

# Função principal
main() {
    case "${1:-build}" in
        "clean")
            clean_build
            ;;
        "install")
            check_dependencies
            setup_build
            compile
            install
            ;;
        "run")
            shift
            run "$@"
            ;;
        "build"|"")
            check_dependencies
            setup_build
            compile
            log_success "Build concluído! Execute './build.sh run' para testar"
            ;;
        "help"|"-h"|"--help")
            echo "Uso: $0 [comando]"
            echo ""
            echo "Comandos:"
            echo "  build    Compilar o projeto (padrão)"
            echo "  clean    Limpar arquivos de build"
            echo "  install  Compilar e instalar no sistema"
            echo "  run      Executar o aplicativo"
            echo "  help     Mostrar esta ajuda"
            ;;
        *)
            log_error "Comando desconhecido: $1"
            log "Use '$0 help' para ver os comandos disponíveis"
            exit 1
            ;;
    esac
}

# Verificar se estamos no diretório correto
if [ ! -f "meson.build" ]; then
    log_error "Este script deve ser executado no diretório raiz do projeto"
    exit 1
fi

main "$@"
