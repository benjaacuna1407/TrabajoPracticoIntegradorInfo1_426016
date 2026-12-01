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
	
	printf("Ya puedes hablar con el bot!!\n");
	
	while (1) {
		char url_updates[256];
		snprintf(url_updates, sizeof(url_updates), "https://api.telegram.org/bot%s/getUpdates?offset=%ld", token, offset);
		char *json = realizar_peticion(url_updates);
		
		if (json) {
			long update_id = extraer_entero(json, "\"update_id\":");
			if (update_id != 0) {
				offset = update_id + 1;
				
				long chat_id = 0;
				long fecha_unix = 0;
				char nombre[100] = "";
				char texto[256] = "";
				
				const char *chat_ptr = strstr(json, "\"chat\":");
				if (chat_ptr) {
					chat_id = extraer_entero(chat_ptr, "\"id\":");
					extraer_texto(chat_ptr, "\"first_name\":\"", nombre);
					fecha_unix = extraer_entero(chat_ptr, "\"date\":");
				}
				extraer_texto(json, "\"text\":\"", texto);
				
				if (chat_id != 0 && strlen(texto) > 0) {
					FILE *log = fopen("historial.txt", "a");
					if (log) {
						fprintf(log, "[RECIBIDO] Hora Unix: %ld | Nombre: %s | Mensaje: %s\n", fecha_unix, nombre, texto);
						fclose(log);
					}
					
					char url_send[512] = "";
					char texto_log[256] = "";
					
					if (strstr(texto, "hola") != NULL || strstr(texto, "Hola") != NULL) {
						snprintf(url_send, sizeof(url_send), "https://api.telegram.org/bot%s/sendMessage?chat_id=%ld&text=Hola,%%20%s!", token, chat_id, nombre);
						snprintf(texto_log, sizeof(texto_log), "Hola, %s! Como estas?", nombre);
					}
				
					else if (strstr(texto, "chau") != NULL || strstr(texto, "Chau") != NULL) {
						snprintf(url_send, sizeof(url_send), "https://api.telegram.org/bot%s/sendMessage?chat_id=%ld&text=Chau,%%20%s!%%20Nos%%20vemos!", token, chat_id, nombre);
						snprintf(texto_log, sizeof(texto_log), "Chau, %s! Nos vemos!", nombre);
					}
					
					if (strlen(url_send) > 0) {
						char *res = realizar_peticion(url_send);
						if (res) {
							long fecha_envio = extraer_entero(res, "\"date\":");
							FILE *log_env = fopen("historial.txt", "a");
							if (log_env) {
								fprintf(log_env, "[ENVIADO]  Hora Unix: %ld | Nombre: Bot | Mensaje: %s\n", fecha_envio, texto_log);
								fclose(log_env);
							}
							free(res);
						}
					}
				}
			}
			free(json);
		}
		sleep(2);
	}
	return 0;
}
