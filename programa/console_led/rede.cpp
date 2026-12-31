// A rede própria, a página e a conversa com os celulares, tudo com o que já vem no núcleo da ESP32.
#include "rede.h"
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <lwip/sockets.h>
#include <atomic>
#include "config.h"
#include "pagina.h"

static constexpr int CLIENTES = 9;

struct Cliente {
  int fd = -1;
  uint32_t quem = 0;             // 0 até se apresentar
  uint32_t mandado = 0;          // resumo do último estado que recebeu
  bool assiste = false;
};

struct Envio {
  int fd;
  bool quadro;
  size_t tamanho;
  uint8_t dados[];
};

static Mesa *mesa;
static Cliente clientes[CLIENTES];
static SemaphoreHandle_t trava;
static httpd_handle_t servidor;
static DNSServer dns;
static char inicio[40];          // para onde vai quem pede qualquer outro endereço
static std::atomic<int> quadrosNoCaminho{0};

void travar() { xSemaphoreTake(trava, portMAX_DELAY); }
void soltar() { xSemaphoreGive(trava); }

static Cliente *achar(int fd) {
  for (Cliente &c : clientes) {
    if (c.fd == fd) return &c;
  }
  return nullptr;
}

static void desligarCliente(int fd) {
  Cliente *c = achar(fd);
  if (!c) return;
  uint32_t quem = c->quem;
  *c = Cliente();
  for (const Cliente &o : clientes) {
    if (quem && o.quem == quem) return;      // já voltou por outra conexão
  }
  mesa->desligou(quem);
}

static esp_err_t aoAbrir(httpd_handle_t, int fd) {
  int um = 1;
  setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &um, sizeof um);
  return ESP_OK;
}

static void aoFechar(httpd_handle_t, int fd) {
  travar();
  desligarCliente(fd);
  soltar();
  close(fd);
}

static esp_err_t pagina(httpd_req_t *r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, static_cast<const char *>(r->user_ctx), HTTPD_RESP_USE_STRLEN);
}

// Os celulares pedem um endereço conhecido para saber se há internet. Mandá-los à página é o que a faz abrir sozinha.
static esp_err_t outro(httpd_req_t *r) {
  httpd_resp_set_status(r, "302 Found");
  httpd_resp_set_hdr(r, "Location", inicio);
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, nullptr, 0);
}

static esp_err_t conversa(httpd_req_t *r) {
  int fd = httpd_req_to_sockfd(r);
  if (r->method == HTTP_GET) return ESP_OK;         // acabou de ligar; nem toda versão do núcleo avisa, e por isso o registro é na primeira mensagem
  char texto[24] = {};
  httpd_ws_frame_t f = {};
  esp_err_t erro = httpd_ws_recv_frame(r, &f, 0);
  if (erro != ESP_OK) return erro;
  if (f.len >= sizeof texto) return ESP_FAIL;       // nada nosso é tão grande: fecha
  if (!f.len) return ESP_OK;
  f.payload = reinterpret_cast<uint8_t *>(texto);
  erro = httpd_ws_recv_frame(r, &f, f.len);
  if (erro != ESP_OK || f.type != HTTPD_WS_TYPE_TEXT) return erro;

  travar();
  Cliente *c = achar(fd);
  if (!c && (c = achar(-1))) c->fd = fd;
  if (c && texto[0] == 'o') {                       // o1a2b3c4d: quem é
    c->quem = strtoul(texto + 1, nullptr, 16);
    c->mandado = 0;
    mesa->mensagem(c->quem, ".");
  } else if (c && texto[0] == 'q') {                // quer ver a tela
    c->assiste = true;
  } else if (c) {
    mesa->mensagem(c->quem, texto);
  }
  soltar();
  return c ? ESP_OK : ESP_FAIL;                     // lotado: fecha, e o celular tenta de novo
}

// Roda na tarefa do servidor, que é a única que escreve nas conexões.
static void entregar(void *arg) {
  Envio *e = static_cast<Envio *>(arg);
  if (httpd_ws_get_fd_info(servidor, e->fd) == HTTPD_WS_CLIENT_WEBSOCKET) {
    httpd_ws_frame_t f = {};
    f.type = e->quadro ? HTTPD_WS_TYPE_BINARY : HTTPD_WS_TYPE_TEXT;
    f.payload = e->dados;
    f.len = e->tamanho;
    if (httpd_ws_send_frame_async(servidor, e->fd, &f) != ESP_OK) httpd_sess_trigger_close(servidor, e->fd);
  }
  if (e->quadro) quadrosNoCaminho--;
  free(e);
}

static bool mandar(int fd, bool quadro, const void *dados, size_t tamanho) {
  Envio *e = static_cast<Envio *>(malloc(sizeof(Envio) + tamanho));
  if (!e) return false;
  e->fd = fd;
  e->quadro = quadro;
  e->tamanho = tamanho;
  memcpy(e->dados, dados, tamanho);
  if (quadro) quadrosNoCaminho++;
  if (httpd_queue_work(servidor, entregar, e) == ESP_OK) return true;
  if (quadro) quadrosNoCaminho--;
  free(e);
  return false;
}

void redeAvisar(const Quadro &q) {
  static uint8_t rgb[LEDS * 3];
  bool pintado = false, cabe = quadrosNoCaminho == 0;      // rede lenta perde quadro, não acumula
  char texto[400];
  for (Cliente &c : clientes) {
    if (c.fd < 0) continue;
    if (c.assiste && cabe) {
      for (int i = 0; !pintado && i < LEDS; i++) {
        const Cor &p = q.p[i / N][i % N];
        const float cores[3] = {p.r, p.g, p.b};
        for (int k = 0; k < 3; k++) rgb[i * 3 + k] = cores[k] <= 0 ? 0 : cores[k] >= 1 ? 255 : cores[k] * 255;
      }
      pintado = true;
      mandar(c.fd, true, rgb, sizeof rgb);
    }
    if (!c.quem) continue;
    int n = mesa->estado(c.quem, texto, sizeof texto);
    uint32_t resumo = 2166136261u;
    for (int i = 0; i < n; i++) resumo = (resumo ^ uint8_t(texto[i])) * 16777619u;
    if (n && resumo != c.mandado && mandar(c.fd, false, texto, n)) c.mandado = resumo;
  }
}

static bool entrarEmCasa() {
  if (!CASA_NOME[0]) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(CASA_NOME, CASA_SENHA);
  for (int i = 0; i < 200 && WiFi.status() != WL_CONNECTED; i++) delay(100);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Não consegui entrar na rede de casa. Vou criar a minha.");
    WiFi.disconnect(true);
    return false;
  }
  MDNS.begin("console-led");
  strcpy(inicio, "/");
  Serial.printf("Na rede %s. Abra http://%s\n", CASA_NOME, WiFi.localIP().toString().c_str());
  return true;
}

static bool criarRede() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(REDE_NOME, REDE_SENHA[0] ? REDE_SENHA : nullptr, REDE_CANAL, 0, 8)) return false;
  WiFi.setSleep(false);
  IPAddress ip = WiFi.softAPIP();
  dns.start(53, "*", ip);                           // todo nome leva para cá
  snprintf(inicio, sizeof inicio, "http://%s/", ip.toString().c_str());
  Serial.printf("Rede \"%s\". Abra %s\n", REDE_NOME, inicio);
  return true;
}

bool redeIniciar(Mesa &m) {
  mesa = &m;
  trava = xSemaphoreCreateMutex();
  if (!entrarEmCasa() && !criarRede()) return false;

  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.core_id = 0;                                    // a rede num núcleo, o jogo no outro
  c.stack_size = 6144;
  c.max_open_sockets = 12;
  c.lru_purge_enable = true;                        // conexão parada dá lugar a quem chega; quem joga dá sinal a cada 2 s
  c.send_wait_timeout = 1;
  c.recv_wait_timeout = 2;
  c.uri_match_fn = httpd_uri_match_wildcard;
  c.open_fn = aoAbrir;
  c.close_fn = aoFechar;
  if (httpd_start(&servidor, &c) != ESP_OK) return false;

  auto rota = [](const char *endereco, esp_err_t (*quem)(httpd_req_t *), const char *html, bool ws) {
    httpd_uri_t u = {};
    u.uri = endereco;
    u.method = HTTP_GET;
    u.handler = quem;
    u.user_ctx = const_cast<char *>(html);
    u.is_websocket = ws;
    httpd_register_uri_handler(servidor, &u);
  };
  rota("/", pagina, PAGINA, false);
  rota("/tela", pagina, TELA, false);
  rota("/ws", conversa, nullptr, true);
  rota("/*", outro, nullptr, false);
  return true;
}
