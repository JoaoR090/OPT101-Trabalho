import unittest

from server import parse_game_line, parse_serial_line


class ParseSerialLineTests(unittest.TestCase):
    """Verifica a interpretação das mensagens seriais produzidas pelo Arduino."""

    def test_parses_arduino_packet_output(self):
        # Uma linha de pacote deve expor seus campos numéricos.
        packet = parse_serial_line(
            "Rcvd 5 Destino: 37 Origem: 48 Controle: 0 Dados: 12 : "
        )

        self.assertEqual(
            packet,
            {
                "size": 5,
                "destination": 37,
                "source": 48,
                "control": 0,
                "data": 12,
            },
        )

    def test_parses_additional_payload_bytes(self):
        # Bytes adicionais depois do separador são guardados em uma lista.
        packet = parse_serial_line(
            "Rcvd 6 Destino: 48 Origem: 37 Controle: 0 Dados: 9 : 10 "
        )

        self.assertEqual(packet["extra"], [10])

    def test_ignores_regular_diagnostic_lines(self):
        # Mensagens que não são pacotes continuam sendo logs comuns.
        self.assertIsNone(parse_serial_line("Confirmacao recebida"))


class ParseGameLineTests(unittest.TestCase):
    """Verifica a interpretação dos eventos de jogo impressos pela placa mestre."""

    def test_parses_game_start(self):
        self.assertEqual(parse_game_line("JOGO INICIO"), {"event": "inicio"})

    def test_parses_command_flag(self):
        # O comando informa qual bandeira o jogador deve levantar.
        self.assertEqual(
            parse_game_line("JOGO CMD 2"), {"event": "cmd", "bandeira": 2}
        )

    def test_parses_hit_fields(self):
        self.assertEqual(
            parse_game_line("JOGO ACERTO pontos=3 tempo=3800"),
            {"event": "acerto", "pontos": 3, "tempo": 3800},
        )

    def test_parses_error_reason_as_text(self):
        # O motivo é texto; os demais valores numéricos viram inteiros.
        self.assertEqual(
            parse_game_line("JOGO ERRO motivo=bandeira vidas=2"),
            {"event": "erro", "motivo": "bandeira", "vidas": 2},
        )

    def test_parses_game_over(self):
        self.assertEqual(
            parse_game_line("JOGO FIM pontos=7"), {"event": "fim", "pontos": 7}
        )

    def test_ignores_packets_and_unknown_lines(self):
        self.assertIsNone(parse_game_line("Rcvd 5 Destino: 23 Origem: 48 Controle: 2 Dados: 1 : 12 "))
        self.assertIsNone(parse_game_line("JOGO PAUSA"))
        self.assertIsNone(parse_game_line("Bandeira levantada"))


if __name__ == "__main__":
    unittest.main()
