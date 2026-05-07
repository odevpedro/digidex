#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define DEFAULT_PORT 8080
#define REQUEST_MAX 8192
#define INITIAL_BODY_CAP 16384
#define DAPI_BASE_URL "https://digi-api.com/api/v1/digimon"

static int g_server_fd = -1;

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buffer;

static void handle_signal(int sig) {
    (void)sig;
    if (g_server_fd >= 0) {
        close(g_server_fd);
    }
    puts("\nServidor encerrado.");
    exit(0);
}

static int buffer_init(Buffer *buf) {
    buf->data = malloc(INITIAL_BODY_CAP);
    if (!buf->data) return 0;
    buf->data[0] = '\0';
    buf->len = 0;
    buf->cap = INITIAL_BODY_CAP;
    return 1;
}

static int buffer_append(Buffer *buf, const char *chunk, size_t chunk_len) {
    if (buf->len + chunk_len + 1 > buf->cap) {
        size_t next_cap = buf->cap;
        while (buf->len + chunk_len + 1 > next_cap) {
            next_cap *= 2;
        }
        char *next = realloc(buf->data, next_cap);
        if (!next) return 0;
        buf->data = next;
        buf->cap = next_cap;
    }

    memcpy(buf->data + buf->len, chunk, chunk_len);
    buf->len += chunk_len;
    buf->data[buf->len] = '\0';
    return 1;
}

static void buffer_free(Buffer *buf) {
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

static int is_unreserved(unsigned char c) {
    return isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~';
}

static void url_decode(const char *src, char *dst, size_t dst_size) {
    size_t i = 0;
    size_t j = 0;

    while (src[i] != '\0' && j + 1 < dst_size) {
        if (src[i] == '%' && isxdigit((unsigned char)src[i + 1]) && isxdigit((unsigned char)src[i + 2])) {
            char hex[3] = {src[i + 1], src[i + 2], '\0'};
            dst[j++] = (char)strtol(hex, NULL, 16);
            i += 3;
        } else if (src[i] == '+') {
            dst[j++] = ' ';
            i++;
        } else {
            dst[j++] = src[i++];
        }
    }

    dst[j] = '\0';
}

static void url_encode(const char *src, char *dst, size_t dst_size) {
    static const char hex[] = "0123456789ABCDEF";
    size_t j = 0;

    for (size_t i = 0; src[i] != '\0' && j + 1 < dst_size; i++) {
        unsigned char c = (unsigned char)src[i];
        if (is_unreserved(c)) {
            dst[j++] = (char)c;
        } else if (j + 3 < dst_size) {
            dst[j++] = '%';
            dst[j++] = hex[c >> 4];
            dst[j++] = hex[c & 15];
        } else {
            break;
        }
    }

    dst[j] = '\0';
}

static int get_query_param(const char *query, const char *name, char *out, size_t out_size) {
    size_t name_len = strlen(name);
    const char *cursor = query;

    while (cursor && *cursor) {
        const char *next = strchr(cursor, '&');
        size_t pair_len = next ? (size_t)(next - cursor) : strlen(cursor);

        if (pair_len > name_len && strncmp(cursor, name, name_len) == 0 && cursor[name_len] == '=') {
            size_t value_len = pair_len - name_len - 1;
            char raw[512];
            if (value_len >= sizeof(raw)) value_len = sizeof(raw) - 1;
            memcpy(raw, cursor + name_len + 1, value_len);
            raw[value_len] = '\0';
            url_decode(raw, out, out_size);
            return 1;
        }

        cursor = next ? next + 1 : NULL;
    }

    return 0;
}

static void send_response(int client_fd, int status, const char *status_text, const char *content_type, const char *body) {
    char header[1024];
    size_t body_len = strlen(body);
    int header_len = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Connection: close\r\n"
        "\r\n",
        status,
        status_text,
        content_type,
        body_len
    );

    send(client_fd, header, (size_t)header_len, 0);
    send(client_fd, body, body_len, 0);
}

static void send_json(int client_fd, int status, const char *status_text, const char *body) {
    send_response(client_fd, status, status_text, "application/json; charset=utf-8", body);
}

static int fetch_digimon_json(const char *url, Buffer *response) {
    char command[1400];
    int written = snprintf(command, sizeof(command), "curl -fsSL --max-time 15 \"%s\"", url);
    if (written < 0 || (size_t)written >= sizeof(command)) {
        return 0;
    }

    FILE *pipe = popen(command, "r");
    if (!pipe) {
        return 0;
    }

    char chunk[4096];
    while (fgets(chunk, sizeof(chunk), pipe)) {
        if (!buffer_append(response, chunk, strlen(chunk))) {
            pclose(pipe);
            return 0;
        }
    }

    int rc = pclose(pipe);
    return rc == 0 && response->len > 0;
}

static void build_dapi_url(const char *query, char *url, size_t url_size) {
    char name[256] = "";
    char level[128] = "";
    char page[32] = "0";
    char page_size[32] = "20";
    char encoded_name[768] = "";
    char encoded_level[384] = "";
    int has_any = 0;

    get_query_param(query, "name", name, sizeof(name));
    get_query_param(query, "level", level, sizeof(level));
    get_query_param(query, "page", page, sizeof(page));
    get_query_param(query, "pageSize", page_size, sizeof(page_size));

    snprintf(url, url_size, "%s?", DAPI_BASE_URL);

    if (name[0] != '\0') {
        url_encode(name, encoded_name, sizeof(encoded_name));
        strncat(url, "name=", url_size - strlen(url) - 1);
        strncat(url, encoded_name, url_size - strlen(url) - 1);
        has_any = 1;
    }

    if (level[0] != '\0') {
        url_encode(level, encoded_level, sizeof(encoded_level));
        if (has_any) strncat(url, "&", url_size - strlen(url) - 1);
        strncat(url, "level=", url_size - strlen(url) - 1);
        strncat(url, encoded_level, url_size - strlen(url) - 1);
        has_any = 1;
    }

    if (has_any) strncat(url, "&", url_size - strlen(url) - 1);
    strncat(url, "page=", url_size - strlen(url) - 1);
    strncat(url, page, url_size - strlen(url) - 1);
    strncat(url, "&pageSize=", url_size - strlen(url) - 1);
    strncat(url, page_size, url_size - strlen(url) - 1);
}

static void handle_digimon_route(int client_fd, const char *query) {
    char url[1400];
    Buffer api_response;

    if (!buffer_init(&api_response)) {
        send_json(client_fd, 500, "Internal Server Error", "{\"error\":\"Falha de memoria.\"}");
        return;
    }

    build_dapi_url(query, url, sizeof(url));

    if (!fetch_digimon_json(url, &api_response)) {
        buffer_free(&api_response);
        send_json(client_fd, 502, "Bad Gateway", "{\"error\":\"Nao foi possivel consultar a API publica de Digimon.\"}");
        return;
    }

    send_json(client_fd, 200, "OK", api_response.data);
    buffer_free(&api_response);
}

static void handle_client(int client_fd) {
    char request[REQUEST_MAX + 1];
    ssize_t received = recv(client_fd, request, REQUEST_MAX, 0);
    if (received <= 0) {
        close(client_fd);
        return;
    }

    request[received] = '\0';

    char method[16];
    char target[2048];
    if (sscanf(request, "%15s %2047s", method, target) != 2) {
        send_json(client_fd, 400, "Bad Request", "{\"error\":\"Requisicao invalida.\"}");
        close(client_fd);
        return;
    }

    if (strcmp(method, "OPTIONS") == 0) {
        send_response(client_fd, 204, "No Content", "text/plain", "");
        close(client_fd);
        return;
    }

    if (strcmp(method, "GET") != 0) {
        send_json(client_fd, 405, "Method Not Allowed", "{\"error\":\"Metodo nao suportado.\"}");
        close(client_fd);
        return;
    }

    char *query = strchr(target, '?');
    if (query) {
        *query = '\0';
        query++;
    } else {
        query = "";
    }

    if (strcmp(target, "/api/health") == 0) {
        send_json(client_fd, 200, "OK", "{\"status\":\"ok\",\"source\":\"digi-api.com\"}");
    } else if (strcmp(target, "/api/digimon") == 0) {
        handle_digimon_route(client_fd, query);
    } else {
        send_json(client_fd, 404, "Not Found", "{\"error\":\"Rota nao encontrada.\"}");
    }

    close(client_fd);
}

int main(int argc, char **argv) {
    int port = DEFAULT_PORT;
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Porta invalida: %s\n", argv[1]);
            return 1;
        }
    }

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    g_server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (g_server_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(g_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons((uint16_t)port);

    if (bind(g_server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind");
        close(g_server_fd);
        return 1;
    }

    if (listen(g_server_fd, 16) < 0) {
        perror("listen");
        close(g_server_fd);
        return 1;
    }

    printf("Digidex API server em http://localhost:%d\n", port);
    printf("Rotas: /api/health e /api/digimon?name=Agumon&pageSize=12\n");

    while (1) {
        int client_fd = accept(g_server_fd, NULL, NULL);
        if (client_fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            break;
        }
        handle_client(client_fd);
    }

    close(g_server_fd);
    return 0;
}
