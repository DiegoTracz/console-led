# Console LED

Console de mesa com uma tela de 16 × 16 LEDs, controlado por uma ESP32-S3. A ideia é jogar em 2 a 4 pessoas, uma de cada lado da mesa, com o celular como controle. A caixa tem 184 × 184 mm e é impressa em 3D.

![O console montado](caixa/renders/montado.png)

## O que tem aqui

| Parte | Estado |
|---|---|
| Caixa em 3D: STL prontos e o script que os gera | pronta para as peças de teste; montagem completa ainda não provada |
| Lista de peças e ligações | pronta |
| Programa da ESP32, com dois jogos | testado no simulador; **falta provar na placa de verdade** |
| Versão digital, para jogar no navegador | pronta |

## Jogar agora, sem montar nada

Baixe o repositório e abra [`programa/digital/index.html`](programa/digital/index.html) no navegador. Não precisa de internet nem de instalação. As regras são o mesmo código C++ que roda na ESP32.

![A versão digital no computador e no celular](imagens/digital.png)

- **Cobra**: coma, cresça e não bata em nada. Vence quem sobrar.
- **Raquetes**: defenda o seu lado. Cada um tem 3 vidas. Sozinho, você joga contra um robô.

Faltou gente? Nos dois jogos dá para adicionar até três robôs, um em cada lado vazio.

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
- **Diga a sua fonte nos Ajustes.** Branco total nas 256 luzes pede bem mais do que 3 A. O programa calcula o consumo de cada imagem e baixa o brilho antes de passar do que a fonte dá.
- Se a tela piscar ou errar cor, encurte o fio de dados ou ponha um 74AHCT125 nele.

## Programa

Fica em [`programa/console_led/`](programa/console_led/) e não usa nenhuma biblioteca além do núcleo da ESP32.

**Pela Arduino IDE:** instale o pacote de placas `esp32`, da Espressif (testado com a versão 3.3.11), abra `console_led.ino`, escolha a placa *ESP32S3 Dev Module* e grave. Com uma placa de 8 MB, escolha também *Flash Size: 8MB* e *Partition Scheme: 8M with spiffs*.

**Pelo `arduino-cli`:**

```bash
cd programa
arduino-cli core install esp32:esp32 \
    --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli compile -u -p /dev/ttyACM0 \
    -b esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB console_led
```

Os pinos e o nome da rede ficam em `config.h`.

**Para jogar no console:**

1. Entre com o celular na rede Wi-Fi **Console LED**. O controle deve abrir sozinho; se não abrir, vá a `http://192.168.4.1`. Se o celular avisar que a rede não tem internet, continue nela.
2. Toque no lado da mesa em que você está. Cada pessoa entra com o próprio celular.
3. Escolha o jogo e toque em Começar.

**Na primeira vez**, abra Ajustes, ligue a imagem de teste e acerte a posição e o giro de cada matriz até ler 1, 2, 3 e 4. Assim não importa em que ordem ou direção você colou as matrizes.

### Simular a placa

[`programa/simular.sh`](programa/simular.sh) roda o programa no [esp32sim](https://github.com/mikroverk/esp32sim), sem a placa: o controle abre em `http://127.0.0.1:8080` e a tela ao vivo em `http://127.0.0.1:8080/tela`. O simulador não imita a rede Wi-Fi própria do console, então nele o programa entra numa rede simulada.

### Mudar ou criar jogos

As regras ficam nos `.h` (`cobra.h`, `raquetes.h`, `mesa.h`), separadas da placa. Depois de mexer:

```bash
programa/testes/rodar.sh       # confere as regras no computador
programa/digital/construir.sh  # refaz a versão digital
```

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

| Parte | Licença |
|---|---|
| Caixa, imagens e este texto | [CC BY-SA 4.0](LICENSE) |
| Programa (`programa/`) | [GPL-3.0](programa/LICENSE) |

As duas deixam usar, modificar e vender, desde que você dê o crédito e mantenha a mesma licença no que mudar. O nome e a marca Blumen Tech não fazem parte delas.

A ideia nasceu do [console de LED em fita do Tech Talkies](https://www.hackster.io/techtalkies1/1d-led-game-console-with-esp32-a4db2c).

Feito por Diego Tracz, da [Blumen Tech](https://blumentech.com.br).
