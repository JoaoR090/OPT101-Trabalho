// Endereço da API local iniciada pelo backend Python.
const API_BASE = "http://127.0.0.1:8000/api";
// A página do jogo consulta o backend mais vezes que o monitor para o cronômetro
// reagir rápido aos eventos da placa mestre.
const POLL_INTERVAL_MS = 250;

// Bandeiras do jogo, na numeração usada pela placa mestre (JOGO CMD n).
const FLAGS = {
  1: { side: "direita", label: "Direita", arrow: "→", board: 48 },
  2: { side: "esquerda", label: "Esquerda", arrow: "←", board: 37 },
};

// Mesmas regras de game.h: janela de resposta e número de vidas.
const RULES = {
  initialWindowMs: 5000,
  stepMs: 400,
  minimumWindowMs: 1500,
  maxLives: 3,
};

// Janela de resposta de uma rodada, igual a tempo_da_rodada() no Arduino.
function roundWindow(points) {
  return Math.max(RULES.initialWindowMs - RULES.stepMs * points, RULES.minimumWindowMs);
}

function initialState() {
  return {
    phase: "waiting", // waiting | ready | command | result | over
    points: 0,
    lives: RULES.maxLives,
    round: 0,
    flag: null,
    roundStartedAt: null,
    windowMs: null,
    answer: null,
    result: null,
    finalPoints: null,
  };
}

// Aplica um evento da API ao estado do jogo. Não acessa a página, só calcula.
function applyEvent(state, event, receivedAt) {
  // Pacote DATA recebido pelo mestre: o campo "data" é o MYID da bandeira.
  if (event.type === "packet" && event.packet && event.packet.control === 2) {
    return state.phase === "command" ? { ...state, answer: event.packet.data } : state;
  }
  if (event.type !== "game" || !event.game) {
    return state;
  }

  const game = event.game;
  switch (game.event) {
    case "inicio":
      return { ...initialState(), phase: "ready" };
    case "cmd":
      return {
        ...state,
        phase: "command",
        round: state.round + 1,
        flag: game.bandeira,
        roundStartedAt: receivedAt,
        windowMs: roundWindow(state.points),
        answer: null,
        result: null,
      };
    case "acerto":
      return {
        ...state,
        phase: "result",
        points: game.pontos ?? state.points + 1,
        result: { kind: "acerto" },
      };
    case "erro":
      return {
        ...state,
        phase: "result",
        lives: game.vidas ?? state.lives - 1,
        result: { kind: "erro", reason: game.motivo },
      };
    case "fim":
      return {
        ...state,
        phase: "over",
        finalPoints: game.pontos ?? state.points,
      };
    default:
      return state;
  }
}

// Permite testar as funções acima com Node, sem navegador.
if (typeof module !== "undefined") {
  module.exports = { applyEvent, initialState, roundWindow, FLAGS };
}

// ---------------------------------------------------------------------------
// Interface: só executa no navegador.
// ---------------------------------------------------------------------------
if (typeof document !== "undefined") {
  const elements = {
    badge: document.querySelector("#connectionBadge"),
    connectionLabel: document.querySelector("#connectionLabel"),
    notice: document.querySelector("#connectionNotice"),
    status: document.querySelector("#gameStatus"),
    headline: document.querySelector("#gameHeadline"),
    flagLeft: document.querySelector("#flagLeft"),
    flagRight: document.querySelector("#flagRight"),
    timer: document.querySelector("#timer"),
    timerBar: document.querySelector("#timerBar"),
    timerLabel: document.querySelector("#timerLabel"),
    result: document.querySelector("#gameResult"),
    points: document.querySelector("#pointsValue"),
    lives: document.querySelector("#livesValue"),
    round: document.querySelector("#roundValue"),
  };

  let state = initialState();
  let lastEventId = 0;
  let firstLoad = true;
  let pollInProgress = false;

  async function request(path) {
    const response = await fetch(`${API_BASE}${path}`);
    const payload = await response.json();
    if (!response.ok) {
      throw new Error(payload.error || `Erro HTTP ${response.status}`);
    }
    return payload;
  }

  function flagLabel(flagId) {
    return FLAGS[flagId] ? FLAGS[flagId].label : `bandeira ${flagId}`;
  }

  function showConnection(connected, message) {
    elements.badge.dataset.connected = String(connected);
    elements.connectionLabel.textContent = connected ? "Mestre conectado" : "Desconectado";
    elements.notice.hidden = connected;
    if (!connected) {
      elements.notice.textContent = message;
    }
  }

  function renderResult() {
    const result = state.result;
    elements.result.hidden = !result && state.phase !== "over";

    if (state.phase === "over") {
      elements.result.dataset.kind = "info";
      elements.result.textContent = "Um novo jogo começa em instantes.";
      return;
    }
    if (!result) return;

    if (result.kind === "acerto") {
      elements.result.dataset.kind = "success";
      elements.result.textContent = "Acertou! +1 ponto";
    } else if (result.reason === "bandeira") {
      elements.result.dataset.kind = "error";
      const answered = state.answer ? ` — você levantou a ${flagLabel(state.answer)}` : "";
      elements.result.textContent = `Bandeira errada${answered}. -1 vida`;
    } else {
      elements.result.dataset.kind = "error";
      elements.result.textContent = "Tempo esgotado. -1 vida";
    }
  }

  function render() {
    const flag = FLAGS[state.flag];
    const activeSide = state.phase === "command" && flag ? flag.side : null;
    elements.flagLeft.dataset.active = String(activeSide === "esquerda");
    elements.flagRight.dataset.active = String(activeSide === "direita");
    elements.timer.hidden = state.phase !== "command";

    const texts = {
      waiting: ["Aguardando o mestre", "Aguardando o início do jogo"],
      ready: ["Jogo iniciado", "Prepare-se…"],
      command: ["Rodada " + state.round, flag ? `Levante a bandeira da ${flag.label.toUpperCase()}` : "Levante a bandeira"],
      result: ["Rodada " + state.round, flag ? `Era a bandeira da ${flag.label}` : ""],
      over: ["Fim de jogo", `${state.finalPoints} ${state.finalPoints === 1 ? "ponto" : "pontos"}`],
    };
    const [status, headline] = texts[state.phase];
    elements.status.textContent = status;
    elements.headline.textContent = headline;
    elements.headline.dataset.phase = state.phase;

    const lives = Math.max(0, state.lives);
    elements.points.textContent = state.points;
    elements.lives.textContent = "♥".repeat(lives) + "♡".repeat(Math.max(0, RULES.maxLives - lives));
    elements.lives.setAttribute("aria-label", `${lives} ${lives === 1 ? "vida" : "vidas"}`);
    elements.round.textContent = state.round;

    renderResult();
  }

  // Atualiza a barra do cronômetro enquanto a rodada está aberta.
  function tickTimer() {
    if (state.phase === "command" && state.roundStartedAt !== null) {
      const remaining = Math.max(0, state.windowMs - (Date.now() - state.roundStartedAt));
      elements.timerBar.style.width = `${(remaining / state.windowMs) * 100}%`;
      elements.timerLabel.textContent = `${(remaining / 1000).toFixed(1).replace(".", ",")} s`;
    }
    window.requestAnimationFrame(tickTimer);
  }

  async function poll() {
    if (pollInProgress) return;
    pollInProgress = true;
    try {
      const [status, result] = await Promise.all([
        request("/status"),
        request(`/events?after=${lastEventId}`),
      ]);
      showConnection(
        status.connected,
        "A placa mestre não está conectada. Abra o monitor serial, selecione a porta e clique em Conectar.",
      );

      for (const event of result.events) {
        // Na primeira carga, reconstrói o jogo pelo horário registrado no backend;
        // depois, usa o momento em que o evento chegou à página.
        const receivedAt = firstLoad ? Date.parse(event.timestamp) : Date.now();
        state = applyEvent(state, event, receivedAt);
        lastEventId = Math.max(lastEventId, event.id);
      }
      firstLoad = false;
      render();
    } catch (error) {
      showConnection(false, `Backend indisponível: ${error.message}`);
    } finally {
      pollInProgress = false;
    }
  }

  render();
  poll();
  window.setInterval(poll, POLL_INTERVAL_MS);
  window.requestAnimationFrame(tickTimer);
}
