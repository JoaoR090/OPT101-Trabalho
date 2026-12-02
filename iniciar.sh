#!/usr/bin/env bash
# Inicia o backend (API serial, porta 8000) e o frontend (porta 5500) juntos.
# Na primeira execução, cria o ambiente virtual e instala as dependências.
# Ctrl+C encerra os dois.
set -euo pipefail

FRONTEND_PORTA=5500
RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VENV="$RAIZ/backend/.venv"
PYTHON="$VENV/bin/python"

cd "$RAIZ"

# Ambiente virtual do backend: criado uma vez e reaproveitado depois.
if [ ! -x "$PYTHON" ]; then
  echo "Criando o ambiente virtual em backend/.venv..."
  python3 -m venv "$VENV"
fi
if ! "$PYTHON" -c "import serial" 2>/dev/null; then
  echo "Instalando as dependências do backend..."
  "$PYTHON" -m pip install -r backend/requirements.txt
fi

# Encerra os dois servidores ao sair, seja por Ctrl+C ou porque um deles parou.
encerrar() {
  trap - EXIT INT TERM
  echo
  echo "Encerrando backend e frontend..."
  kill "$BACKEND_PID" "$FRONTEND_PID" 2>/dev/null || true
  wait 2>/dev/null || true
}
trap encerrar EXIT INT TERM

# -u: mostra as mensagens do Python no terminal assim que são impressas.
"$PYTHON" -u backend/server.py &
BACKEND_PID=$!

python3 -u -m http.server "$FRONTEND_PORTA" --bind 127.0.0.1 --directory frontend &
FRONTEND_PID=$!

echo
echo "Monitor serial:  http://127.0.0.1:$FRONTEND_PORTA"
echo "Página do jogo:  http://127.0.0.1:$FRONTEND_PORTA/game.html"
echo "Pressione Ctrl+C para encerrar."
echo

# Se um dos servidores parar (por exemplo, porta já em uso), encerra o outro.
wait -n "$BACKEND_PID" "$FRONTEND_PID" || true
