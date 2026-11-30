// https://github.com/benjaacuna1407/TrabajoPracticoIntegradorInfo1_426016.git

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>

struct Memoria {
	char *datos;
	size_t tam;
};

size_t escribir_memoria(void *contenido, size_t size, size_t nmemb, void *userp) {
	size_t real_size = size * nmemb;
	struct Memoria *mem = (struct Memoria *)userp;
	char *ptr = realloc(mem->datos, mem->tam + real_size + 1);
	if (!ptr) return 0;
	mem->datos = ptr;
	memcpy(&(mem->datos[mem->tam]), contenido, real_size);
	mem->tam += real_size;
	mem->datos[mem->tam] = '\0';
	return real_size;
}

char *realizar_peticion(const char *url) {
	CURL *curl = curl_easy_init();
	struct Memoria chunk = {malloc(1), 0};
	if (!curl) return NULL;
	
	curl_easy_setopt(curl, CURLOPT_URL, url);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, escribir_memoria);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
	curl_easy_perform(curl);
	curl_easy_cleanup(curl);
	return chunk.datos;
}

long extraer_entero(const char *json, const char *clave) {
	const char *pos = strstr(json, clave);
	return pos ? atol(pos + strlen(clave)) : 0;
}

void extraer_texto(const char *json, const char *clave, char *destino) {
	const char *inicio = strstr(json, clave);
	if (!inicio) {
		destino[0] = '\0';
		return;
	}
	inicio += strlen(clave);
	const char *fin = strchr(inicio, '"');
	if (!fin) {
		destino[0] = '\0';
		return;
	}
	size_t len = fin - inicio;
	strncpy(destino, inicio, len);
	destino[len] = '\0';
}

int main(int argc, char *argv[]) {
	if (argc < 2) {
		printf("Uso: %s <token.txt>\n", argv[0]);
		return 1;
	}
	
	FILE *f = fopen(argv[1], "r");
	if (!f) {
		printf("No se pudo abrir el archivo del token.\n");
		return 1;
	}
	char token[100];
	fscanf(f, "%99s", token);
	fclose(f);
	
	char url[512], texto[256], respuesta[256];
	long offset = 0;
	
	printf("Bot iniciado...\n");
	
	while (1) {
		snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/getUpdates?offset=%ld", token, offset);
		char *json = realizar_peticion(url);
		
		if (json && strstr(json, "\"update_id\":")) {
			offset = extraer_entero(json, "\"update_id\":") + 1;
			
			const char *chat_ptr = strstr(json, "\"chat\":");
			long chat_id = chat_ptr ? extraer_entero(chat_ptr, "\"id\":") : 0;
			extraer_texto(json, "\"text\":\"", texto);
			
			if (chat_id != 0 && strlen(texto) > 0) {
				printf("Mensaje: %s\n", texto);
				
				if (strcmp(texto, "hola") == 0 || strcmp(texto, "Hola") == 0)
					strcpy(respuesta, "Hola!%20Como%20estas?");
				else if (strcmp(texto, "chau") == 0 || strcmp(texto, "Chau") == 0)
					strcpy(respuesta, "Chau!%20Nos%20vemos.");
				else
					strcpy(respuesta, "No%20entendi%20el%20mensaje.");
				
				snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/sendMessage?chat_id=%ld&text=%s",
						 token, chat_id, respuesta);
				char *res = realizar_peticion(url);
				free(res);
			}
		}
		free(json);
		sleep(2);
	}
	return 0;
}
