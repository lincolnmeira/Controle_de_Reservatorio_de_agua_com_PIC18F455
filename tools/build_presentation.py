from pathlib import Path
import shutil

from reportlab.lib import colors
from reportlab.lib.enums import TA_LEFT, TA_CENTER
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen import canvas
from reportlab.platypus import Image, Paragraph, Table, TableStyle
from PIL import Image as PILImage


ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "docs" / "referencias" / "Apresentacao_Final_original.pdf"
OUT = ROOT / "output" / "pdf" / "Apresentacao_Final.pdf"
TMP = ROOT / "tmp" / "pdfs"
PDFTOPPM = shutil.which("pdftoppm")
W, H = 960, 540

NAVY = colors.HexColor("#064C7B")
BLUE = colors.HexColor("#0071B2")
BLUE2 = colors.HexColor("#0C5A8A")
GOLD = colors.HexColor("#D8B239")
GREEN = colors.HexColor("#2E8B57")
RED = colors.HexColor("#C92D2D")
INK = colors.HexColor("#202B36")
MUTED = colors.HexColor("#5E6B76")
PALE = colors.HexColor("#F3F7FA")
GRID = colors.HexColor("#C9D4DE")
WHITE = colors.white

FONT_DIR = Path(r"C:\Windows\Fonts")
pdfmetrics.registerFont(TTFont("Arial", str(FONT_DIR / "arial.ttf")))
pdfmetrics.registerFont(TTFont("Arial-Bold", str(FONT_DIR / "arialbd.ttf")))
pdfmetrics.registerFont(TTFont("Arial-Italic", str(FONT_DIR / "ariali.ttf")))

STYLES = {
    "body": ParagraphStyle("body", fontName="Arial", fontSize=15, leading=19, textColor=INK, alignment=TA_LEFT),
    "small": ParagraphStyle("small", fontName="Arial", fontSize=12, leading=15, textColor=INK, alignment=TA_LEFT),
    "table": ParagraphStyle("table", fontName="Arial", fontSize=11.5, leading=14, textColor=INK, alignment=TA_LEFT),
    "table_white": ParagraphStyle("table_white", fontName="Arial-Bold", fontSize=11.5, leading=14, textColor=WHITE, alignment=TA_LEFT),
    "center": ParagraphStyle("center", fontName="Arial", fontSize=14, leading=18, textColor=INK, alignment=TA_CENTER),
}


def para(c, text, x, top, width, style="body"):
    p = Paragraph(text, STYLES[style])
    _, height = p.wrap(width, H)
    p.drawOn(c, x, top - height)
    return top - height


def header_footer(c, page, active):
    c.setFillColor(NAVY)
    c.rect(0, H - 23, W, 23, stroke=0, fill=1)
    labels = ["Problema", "Arquitetura", "Operação", "Firmware", "Simulação", "Placa", "Próximos passos"]
    xs = [24, 151, 287, 414, 536, 662, 778]
    for i, (label, x) in enumerate(zip(labels, xs)):
        c.setFillColor(WHITE if i == active else colors.HexColor("#B8CCD9"))
        c.setFont("Arial-Bold" if i == active else "Arial", 9.5)
        c.drawString(x, H - 15, label)
        if i == active:
            c.setFillColor(GOLD)
            c.circle(x + 3, H - 21, 2.2, stroke=0, fill=1)
    c.setFillColor(NAVY)
    c.rect(0, 0, W, 19, stroke=0, fill=1)
    c.setFillColor(GOLD)
    c.rect(0, 19, W, 2, stroke=0, fill=1)
    c.setFillColor(WHITE)
    c.setFont("Arial-Bold", 8.5)
    c.drawString(22, 6, "CETEC / UFRB")
    c.setFont("Arial", 8.5)
    c.drawCentredString(W / 2, 6, "Controle de reservatório de água")
    c.drawRightString(W - 60, 6, "2026")
    c.setFont("Arial-Bold", 8.5)
    c.drawRightString(W - 22, 6, f"{page} / 9")


def title(c, text, subtitle=None):
    c.setFillColor(BLUE)
    c.setFont("Arial-Bold", 25)
    c.drawString(30, H - 58, text)
    if subtitle:
        c.setFillColor(MUTED)
        c.setFont("Arial", 13)
        c.drawString(32, H - 80, subtitle)


def panel(c, x, y, w, h, heading=None, accent=BLUE):
    c.setFillColor(PALE)
    c.setStrokeColor(GRID)
    c.setLineWidth(0.8)
    c.roundRect(x, y, w, h, 8, stroke=1, fill=1)
    if heading:
        c.setFillColor(accent)
        c.roundRect(x, y + h - 32, w, 32, 8, stroke=0, fill=1)
        c.rect(x, y + h - 32, w, 8, stroke=0, fill=1)
        c.setFillColor(WHITE)
        c.setFont("Arial-Bold", 15)
        c.drawString(x + 14, y + h - 21, heading)


def bullets(c, items, x, top, width, font=15, leading=19, color=INK, gap=10):
    style = ParagraphStyle("bullet", fontName="Arial", fontSize=font, leading=leading, textColor=color, alignment=TA_LEFT)
    y = top
    for item in items:
        c.setFillColor(BLUE)
        c.rect(x, y - 10, 5, 5, stroke=0, fill=1)
        p = Paragraph(item, style)
        _, h = p.wrap(width - 18, H)
        p.drawOn(c, x + 16, y - h)
        y -= h + gap
    return y


def make_table(data, widths, font="table", header=True, row_bgs=None, padd=7):
    converted = []
    for ri, row in enumerate(data):
        converted.append([Paragraph(str(v), STYLES["table_white"] if header and ri == 0 else STYLES[font]) for v in row])
    t = Table(converted, colWidths=widths, repeatRows=1 if header else 0, hAlign="LEFT")
    commands = [
        ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
        ("GRID", (0, 0), (-1, -1), 0.6, GRID),
        ("LEFTPADDING", (0, 0), (-1, -1), padd),
        ("RIGHTPADDING", (0, 0), (-1, -1), padd),
        ("TOPPADDING", (0, 0), (-1, -1), padd),
        ("BOTTOMPADDING", (0, 0), (-1, -1), padd),
    ]
    if header:
        commands.append(("BACKGROUND", (0, 0), (-1, 0), NAVY))
    if row_bgs:
        for row, col in row_bgs.items():
            commands.append(("BACKGROUND", (0, row), (-1, row), col))
    else:
        for row in range(1 if header else 0, len(data)):
            if row % 2 == 0:
                commands.append(("BACKGROUND", (0, row), (-1, row), colors.HexColor("#F6F9FB")))
    t.setStyle(TableStyle(commands))
    return t


def draw_table(c, table, x, top):
    _, h = table.wrapOn(c, W, H)
    table.drawOn(c, x, top - h)
    return top - h


def arrow(c, x1, y, x2, color=BLUE):
    c.setStrokeColor(color)
    c.setFillColor(color)
    c.setLineWidth(2)
    c.line(x1, y, x2 - 9, y)
    p = c.beginPath()
    p.moveTo(x2 - 9, y + 5)
    p.lineTo(x2, y)
    p.lineTo(x2 - 9, y - 5)
    p.close()
    c.drawPath(p, stroke=0, fill=1)


def add_page(c, page, active):
    c.setFillColor(WHITE)
    c.rect(0, 0, W, H, stroke=0, fill=1)
    header_footer(c, page, active)


def crop_evidence():
    import subprocess
    if not PDFTOPPM:
        raise RuntimeError("pdftoppm (Poppler) precisa estar disponível no PATH para extrair as capturas do PDF de referência.")
    TMP.mkdir(parents=True, exist_ok=True)
    prefix = TMP / "source6"
    subprocess.run([
        PDFTOPPM,
        "-f", "6", "-l", "6", "-png", "-r", "180", str(SRC), str(prefix)
    ], check=True)
    prefix8 = TMP / "source8"
    subprocess.run([
        PDFTOPPM,
        "-f", "8", "-l", "8", "-png", "-r", "180", str(SRC), str(prefix8)
    ], check=True)
    s6 = PILImage.open(TMP / "source6-6.png").convert("RGB")
    s8 = PILImage.open(TMP / "source8-8.png").convert("RGB")
    s6.crop((545, 203, 856, 331)).save(TMP / "simulacao_lcd_34.png")
    s6.crop((545, 367, 856, 480)).save(TMP / "simulacao_lcd_99.png")
    s8.crop((100, 170, 808, 361)).save(TMP / "acepic_serial.png")


def draw_image(c, path, x, y, w, h):
    img = Image(str(path), width=w, height=h, kind="proportional")
    iw, ih = img.drawWidth, img.drawHeight
    img.drawOn(c, x + (w - iw) / 2, y + (h - ih) / 2)


def build():
    crop_evidence()
    OUT.parent.mkdir(parents=True, exist_ok=True)
    c = canvas.Canvas(str(OUT), pagesize=(W, H), pageCompression=1)
    c.setTitle("Saneamento: controle de reservatório de água com PIC18F4550")
    c.setAuthor("Antônio Francisco e Lincoln Meira de Santana")
    c.setSubject("Projeto Final de Sistemas Microcontrolados - UFRB")

    # 1. Capa
    add_page(c, 1, -1)
    c.setFillColor(BLUE)
    c.setFont("Arial-Bold", 35)
    c.drawCentredString(W / 2, 348, "Saneamento: controle de")
    c.drawCentredString(W / 2, 304, "reservatório de água")
    c.setFillColor(NAVY)
    c.setFont("Arial-Bold", 23)
    c.drawCentredString(W / 2, 267, "PIC18F4550")
    c.setFillColor(MUTED)
    c.setFont("Arial", 16)
    c.drawCentredString(W / 2, 222, "Projeto Final - GCET1029 Sistemas Microcontrolados")
    c.drawCentredString(W / 2, 198, "Antônio Francisco  |  Lincoln Meira de Santana")
    c.setFont("Arial", 14)
    c.drawCentredString(W / 2, 160, "UFRB  /  Missão 3 da Nova Indústria Brasil")
    c.drawCentredString(W / 2, 126, "Cruz das Almas, 2026")
    c.showPage()

    # 2. Problema e missão
    add_page(c, 2, 0)
    title(c, "Controle de nível reduz desperdício e falta de água")
    panel(c, 30, 83, 435, 340, "Missão 3 da Nova Indústria Brasil", BLUE)
    bullets(c, [
        "O projeto se relaciona ao eixo de infraestrutura e saneamento.",
        "Reservatório acima do limite desperdiça água tratada e energia de bombeamento.",
        "Nível muito baixo pode interromper o abastecimento e expor a bomba a operação sem água.",
        "O protótipo demonstra controle local com sensor simulado, relé e alarmes.",
    ], 52, 365, 393, font=16, leading=21, gap=13)
    panel(c, 490, 83, 440, 340, "O protótipo", GREEN)
    # tanque esquemático
    c.setStrokeColor(BLUE2)
    c.setLineWidth(4)
    c.roundRect(650, 178, 110, 178, 10, stroke=1, fill=0)
    c.setFillColor(colors.HexColor("#79C7E8"))
    c.rect(655, 218, 100, 80, stroke=0, fill=1)
    c.setStrokeColor(BLUE)
    c.setLineWidth(2)
    for yy in (235, 258, 281):
        c.line(660, yy, 750, yy)
    c.setFillColor(INK)
    c.setFont("Arial-Bold", 12)
    c.drawCentredString(705, 157, "Reservatório hipotético")
    c.setFont("Arial", 11)
    c.drawCentredString(705, 140, "0 a 200 cm")
    para(c, "Potenciômetro mede o nível simulado. O PIC18F4550 decide quando acionar o relé e informa o operador.", 515, 127, 390, "small")
    c.showPage()

    # 3. Arquitetura
    add_page(c, 3, 1)
    title(c, "Um firmware atende à PICGenios e à ACEPIC")
    box_y, box_h = 176, 182
    panel(c, 30, box_y, 245, box_h, "Entradas", BLUE)
    bullets(c, ["Potenciômetro RA0/AN0", "S1-S3 em INT0-INT2", "ADC de 10 bits"], 48, 300, 210, font=15, leading=19, gap=9)
    panel(c, 357, box_y, 250, box_h, "PIC18F4550", NAVY)
    bullets(c, ["Clock real: 8 MHz", "Timer0: tick de 10 ms", "Controle e alarmes", "USART: 9600 bps"], 375, 300, 215, font=15, leading=19, gap=6)
    panel(c, 690, box_y, 240, box_h, "Saídas", GREEN)
    bullets(c, ["Relé: RC0 / RA3", "Buzzer RC1, LEDs RB4/RB5", "LCD no simulador", "Serial no teste físico"], 708, 300, 205, font=14.5, leading=18, gap=6)
    arrow(c, 282, 265, 350)
    arrow(c, 614, 265, 683)
    para(c, "A macro `BOARD_ACEPIC` troca RS do LCD e pino do relé. O projeto mantém HEX distintos para cada placa.", 70, 130, 820, "center")
    c.showPage()

    # 4. Operação
    add_page(c, 4, 2)
    title(c, "Limiares, modos e alarmes")
    data = [
        ["Condição", "Ação do firmware"],
        ["Nível ≤25%", "Liga a bomba em AUTO"],
        ["Nível ≥85%", "Desliga a bomba em AUTO"],
        ["Nível ≥95%", "Desliga a bomba em qualquer modo; alarme de transbordamento"],
        ["Nível ≤10%", "Alarme crítico"],
        ["Ligada 5 s, subida <2 pontos", "Falha: desliga e trava a bomba até S3"],
    ]
    t = make_table(data, [200, 390], font="table", padd=8)
    draw_table(c, t, 30, 425)
    panel(c, 650, 105, 280, 320, "Comandos e alertas", BLUE)
    bullets(c, [
        "S1 alterna AUTO/MANUAL; a troca não desliga a bomba imediatamente.",
        "S2 alterna a bomba em MANUAL. O corte manual ocorre em 95%.",
        "S3 reconhece alarmes e limpa falha; não muda o modo para MANUAL.",
        "Buzzer: crítico 1 bip/s, transbordamento 5 bipes/s, falha contínua.",
    ], 670, 372, 240, font=13.5, leading=17, gap=8)
    para(c, "Parâmetros de demonstração diferem da proposta inicial de falha (30 s e 3 pontos percentuais).", 36, 75, 570, "small")
    c.showPage()

    # 5. Firmware
    add_page(c, 5, 3)
    title(c, "O clock real de 8 MHz define as temporizações")
    panel(c, 30, 95, 430, 325, "Timer0 e aquisição", BLUE)
    bullets(c, [
        "Fosc/4 = 2 MHz; com prescaler 1:8, cada contagem dura 4 µs.",
        "Tick de 10 ms: 2500 contagens, preload `0xF63C`.",
        "ADC: média de quatro leituras; `ADCON2=0x92`, Fosc/32.",
        "Amostragem e controle a cada 100 ms; debounce nominal de 50 ms.",
    ], 52, 361, 390, font=14, leading=18, gap=10)
    panel(c, 490, 95, 440, 325, "Perfil ACEPIC", GREEN)
    bullets(c, [
        "MPLAB X 6.35 e XC8 3.10 no projeto fornecido.",
        "Relé em RA3; LCD em RE0/RE1, desativado na configuração física atual.",
        "USART com BRG16, divisor 207 para ~9615 bps; log a cada 300 ms.",
        "Simulador usa RC0 e RS em RE2. Cada perfil gera seu próprio HEX.",
    ], 512, 361, 395, font=14, leading=18, gap=10)
    c.setFillColor(RED)
    c.setFont("Arial-Bold", 12)
    c.drawString(35, 69, "HEX e objetos de build recebidos não foram recompilados após a correção para 8 MHz.")
    c.showPage()

    # 6. Simulação
    add_page(c, 6, 4)
    title(c, "PICSimLab: roteiro de simulação concluído")
    simdata = [
        ["Entrada", "Resultado registrado", ""],
        ["P1 ≈50%", "Bomba desligada", "OK"],
        ["P1 ≤25%", "Relé liga, RB4 aceso", "OK"],
        ["Nível ≥85%", "Bomba desliga", "OK"],
        ["Nível ≤10%", "Alarme crítico", "OK"],
        ["Nível ≥95%", "Transbordamento", "OK"],
        ["5 s sem subida", "Falha da bomba", "OK"],
        ["S3 / S1", "Reconhece / muda modo", "OK"],
    ]
    t = make_table(simdata, [112, 230, 42], font="table", padd=6)
    draw_table(c, t, 30, 420)
    panel(c, 450, 210, 480, 196, "Capturas do teste PICGenios", BLUE)
    draw_image(c, TMP / "simulacao_lcd_34.png", 470, 292, 210, 88)
    draw_image(c, TMP / "simulacao_lcd_99.png", 700, 292, 210, 88)
    c.setFillColor(MUTED)
    c.setFont("Arial", 11)
    c.drawCentredString(575, 267, "34%: bomba ligada")
    c.drawCentredString(805, 267, "99%: transbordamento")
    para(c, "Resultados e capturas transcritos da apresentação de teste adicionada ao projeto.", 470, 238, 440, "small")
    panel(c, 450, 84, 480, 102, "Resumo", GREEN)
    para(c, "A apresentação registra os limiares, alarmes, falha, S3 e troca de modo como aprovados no PICSimLab.", 470, 137, 440, "small")
    c.showPage()

    # 7. Comparação das placas
    add_page(c, 7, 5)
    title(c, "A ACEPIC exige mapeamento diferente da PICGenios")
    boarddata = [
        ["Recurso", "PICGenios / simulação", "ACEPIC PRO V3"],
        ["Relé", "RC0", "RA3, DIP1-10 ligado"],
        ["RS do LCD", "RE2", "RE0"],
        ["Botões", "RB0, RB1, RB2", "Material identifica B1 em RB0; S2/S3 não demonstrados"],
        ["LCD", "Caracteres exibidos", "Backlight aceso, sem caracteres"],
        ["Estado", "LCD e serial", "Terminal serial do PC"],
        ["Clock", "Perfil de simulação", "8 MHz confirmado pelo usuário"],
    ]
    t = make_table(boarddata, [140, 300, 365], font="table", padd=8)
    draw_table(c, t, 50, 420)
    panel(c, 50, 77, 820, 70, "Firmware por perfil", BLUE)
    para(c, "BOARD_ACEPIC=0 seleciona PICGenios; BOARD_ACEPIC=1 seleciona ACEPIC. O LCD físico segue sem validação e está desativado na configuração atual.", 70, 108, 780, "small")
    c.showPage()

    # 8. Resultado na placa
    add_page(c, 8, 5)
    title(c, "Na ACEPIC: execução serial confirmada, LCD pendente")
    panel(c, 42, 218, 876, 228, "Registro serial apresentado durante o teste", BLUE)
    draw_image(c, TMP / "acepic_serial.png", 68, 242, 824, 170)
    panel(c, 42, 79, 425, 118, "Conexão e gravação", GREEN)
    bullets(c, [
        "DIP1-6, 8 e 9 ligados para enumerar FT232/porta COM.",
        "AN1310ui: Bootloader Mode + RST, Erase, Write, Verify, Run.",
    ], 60, 164, 390, font=12.5, leading=15.5, gap=4)
    panel(c, 490, 79, 428, 118, "Problemas observados", RED)
    bullets(c, [
        "Texto serial truncado; o deck atribui o problema a strings na região reservada ao bootloader.",
        "LCD sem caracteres; a causa continua sem diagnóstico confirmado.",
    ], 508, 164, 392, font=12.5, leading=15.5, gap=4)
    c.showPage()

    # 9. Limitações e futuro
    add_page(c, 9, 6)
    title(c, "Limitações atuais e próximos passos")
    panel(c, 32, 84, 426, 338, "Limitações do protótipo", RED)
    bullets(c, [
        "Potenciômetro representa o nível e não responde ao acionamento da bomba.",
        "Relé sem bomba ou carga conectada; tempos reduzidos para demonstração.",
        "LCD físico sem caracteres e botões S2/S3 sem teste documentado.",
        "Saída serial truncada; causa ainda precisa de confirmação no mapa de memória.",
        "HEX existentes não foram associados a builds reproduzíveis de 8 MHz.",
    ], 52, 365, 385, font=14, leading=18, gap=9)
    panel(c, 500, 84, 428, 338, "Próximos passos", GREEN)
    bullets(c, [
        "Recompilar os dois perfis com 8 MHz e registrar versão e hash dos HEX.",
        "Corrigir a região das strings no firmware gravado pelo bootloader.",
        "Testar LCD, botões, relé e alarmes na ACEPIC.",
        "Adicionar vídeos em `evidencias/simulacao/` e `evidencias/acepic/`.",
        "Usar resultados medidos na redação do relatório técnico final.",
    ], 520, 365, 388, font=14, leading=18, gap=9)
    c.showPage()

    c.save()
    print(OUT)


if __name__ == "__main__":
    build()
