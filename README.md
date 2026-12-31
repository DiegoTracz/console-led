# Console LED

Console de mesa com uma tela de 16 × 16 LEDs, controlado por uma ESP32-S3. A ideia é jogar em 2 a 4 pessoas, uma de cada lado da mesa, com o celular como controle. A caixa tem 184 × 184 mm e é impressa em 3D.

![O console montado](caixa/renders/montado.png)

## O que tem aqui

| Parte | Estado |
|---|---|
| Caixa em 3D: STL prontos e o script que os gera | pronta para as peças de teste; montagem completa ainda não provada |
| Lista de peças e ligações | pronta |
| Programa da ESP32 | **ainda não existe** |

Sem o programa, dá para imprimir, montar e acender a tela com os exemplos do [FastLED](https://github.com/FastLED/FastLED), mas não para jogar.

## Peças

| Peça | Quantidade |
|---|---|
| ESP32-S3 DevKitC | 1 |
| Matriz flexível WS2812B de 8 × 8, 80 × 80 mm | 4 |
| Fonte de 5 V e 3 A, USB-C | 1 |
| Conector USB-C de painel, de encaixe, 2 vias | 1 |
| Placa perfurada de 60 × 40 mm | 1 |
| Capacitor eletrolítico de 1000 µF | 1 |
| Resistor de 330 Ω | 1 |
| Parafuso M3 × 12 autoatarraxante | 8 |
| Módulo de buzzer passivo (opcional) | 1 |
| Fita dupla-face e fios | |

## Ligações

| De | Para |
|---|---|
| 5 V da fonte | 5 V de cada matriz, um fio para cada |
| GND da fonte | GND de cada matriz e da ESP32 |
| GPIO 5 da ESP32 | resistor de 330 Ω, e dele o DIN da primeira matriz |
| DOUT de cada matriz | DIN da seguinte |
| GPIO 6 da ESP32 | sinal do buzzer, com o VCC dele no 3,3 V |

O capacitor vai entre 5 V e GND, na entrada da fonte, com a faixa no GND.

**Cuidados**

- **Nunca ligue a fonte no pino 5V da ESP32 com o USB do computador conectado.** Para programar, use o USB e una só os GNDs. Montado, sem o USB, ligue os 5 V da fonte no pino 5V.
- **Não alimente as matrizes pela ESP32.** Ela não aguenta a corrente.
- **Limite o brilho.** Branco total nas 256 luzes pede bem mais do que 3 A. No FastLED: `FastLED.setMaxPowerInVoltsAndMilliamps(5, 2500)`.
- Se a tela piscar ou errar cor, encurte o fio de dados ou ponha um 74AHCT125 nele.

## Impressão

Os STL estão em [`caixa/`](caixa/), em milímetros. As medidas marcadas com `(?)` em `caixa/console_led.py` são estimadas, então comece pelos testes:

| Antes de imprimir | Prove com |
|---|---|
| corpo | `teste-usbc`, com o seu conector |
| grade | `teste-grade`, em quatro alturas |
| difusor | `teste-difusor`, em quatro espessuras, com um LED aceso atrás |

Depois vêm `corpo`, `fundo`, `moldura`, `grade` e `difusor`. O difusor é branco. A grade em preto evita que a luz passe de um quadrado para o outro.

Confira também a sua ESP32: a caixa foi desenhada para uma placa de 57 × 25,9 mm, sem contar a antena.

![As peças separadas](caixa/renders/explodido.png)

Para mudar medidas, edite `P`, no começo de `caixa/console_led.py`, e gere tudo de novo com o Blender:

```bash
cd caixa
blender -b --python console_led.py
blender -b --python render_console_led.py -- renders
```

O segundo comando confere colisões entre as peças e refaz as imagens.

## Licença

[CC BY-SA 4.0](LICENSE): pode usar, modificar e vender, com crédito e a mesma licença. O nome e a marca Blumen Tech não fazem parte dela.

A ideia nasceu do [console de LED em fita do Tech Talkies](https://www.hackster.io/techtalkies1/1d-led-game-console-with-esp32-a4db2c).

Feito por Diego Tracz, da [Blumen Tech](https://blumentech.com.br).
