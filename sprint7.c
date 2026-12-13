#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAX_LEITURAS 100
#define MAX_LINHA 256
#define MAX_SENSOR 32
#define SENSOR_MIN 0
#define SENSOR_MAX 1023

typedef struct {
    const char *identificador;
    double ganho;
    double desvio;
    double temperaturaMinima;
    double temperaturaMaxima;
} Sensor;

static const Sensor SENSORES[] = {
    {"TEMP1", 260.0, -20.0, -10.0, 190.0},
    {"TEMP2", 250.0, -15.0,   0.0, 150.0},
    {"TEMP3", 240.0, -10.0, -10.0, 100.0}
};

#define NUM_SENSORES ((int)(sizeof(SENSORES) / sizeof(SENSORES[0])))

const Sensor *procurarSensor(const char *identificador) {
    for (int i = 0; i < NUM_SENSORES; i++) {
        if (strcmp(identificador, SENSORES[i].identificador) == 0) {
            return &SENSORES[i];
        }
    }
    return NULL;
}

double sensorParaTemperatura(const Sensor *sensor, int valor) {
    return sensor->ganho * valor / 1023.0 + sensor->desvio;
}

int valorSensorValido(int valor) {
    return valor >= SENSOR_MIN && valor <= SENSOR_MAX;
}

int temperaturaValida(const Sensor *sensor, double temperatura) {
    return temperatura >= sensor->temperaturaMinima &&
           temperatura <= sensor->temperaturaMaxima;
}

int converterInteiro(const char *texto, int *valor) {
    char *fim;
    long convertido = strtol(texto, &fim, 10);
    int convertidoInt = (int)convertido;
    if (*texto == '\0' || fim == texto || *fim != '\0' ||
        (long)convertidoInt != convertido) {
        return 0;
    }
    *valor = convertidoInt;
    return 1;
}

int leituraDuplicada(char sensoresLeitura[][MAX_SENSOR],
                     const int instantes[], int numeroLeituras,
                     const char *sensor, int instante) {
    for (int i = 0; i < numeroLeituras; i++) {
        if (strcmp(sensoresLeitura[i], sensor) == 0 &&
            instantes[i] == instante) {
            return 1;
        }
    }
    return 0;
}

int lerLeituras(char sensoresLeitura[][MAX_SENSOR], int instantes[],
                int valores[], double temperaturas[], int maxLeituras) {
    char linha[MAX_LINHA];
    int numeroLeituras = 0;

    while (numeroLeituras < maxLeituras && fgets(linha, sizeof(linha), stdin)) {
        if (strchr(linha, '\n') == NULL) {
            int caractere = getchar();
            if (caractere != EOF) {
                while (caractere != '\n' && caractere != EOF) {
                    caractere = getchar();
                }
                printf("Linha inválida\n");
                continue;
            }
        }

        char *identificador = strtok(linha, "\t\r\n");
        if (identificador == NULL) {
            continue;
        }
        if (strcmp(identificador, "FIM") == 0) {
            if (strtok(NULL, " \t\r\n") == NULL) {
                break;
            }
            printf("Linha inválida\n");
            continue;
        }

        const Sensor *sensor = procurarSensor(identificador);
        if (sensor == NULL) {
            printf("Sensor desconhecido\n");
            continue;
        }

        char *textoInstante = strtok(NULL, " \t\r\n");
        char *textoValor = strtok(NULL, " \t\r\n");
        char *extra = strtok(NULL, " \t\r\n");
        int instante, valor;
        if (textoInstante == NULL || textoValor == NULL || extra != NULL ||
            !converterInteiro(textoInstante, &instante) ||
            !converterInteiro(textoValor, &valor)) {
            printf("Linha inválida\n");
            continue;
        }

        if (!valorSensorValido(valor)) {
            printf("Valor fora da gama\n");
            continue;
        }

        double temperatura = sensorParaTemperatura(sensor, valor);
        if (!temperaturaValida(sensor, temperatura)) {
            printf("Valor fora da gama\n");
            continue;
        }

        if (leituraDuplicada(sensoresLeitura, instantes, numeroLeituras,
                             identificador, instante)) {
            printf("Leitura duplicada\n");
            continue;
        }

        printf("%.2f\n", temperatura);
        strcpy(sensoresLeitura[numeroLeituras], sensor->identificador);
        instantes[numeroLeituras] = instante;
        valores[numeroLeituras] = valor;
        temperaturas[numeroLeituras] = temperatura;
        numeroLeituras++;
    }

    return numeroLeituras;
}

void apresentarLeituras(char sensoresLeitura[][MAX_SENSOR],
                        const int instantes[], const int valores[],
                        const double temperaturas[], int numeroLeituras) {
    printf("\nLeituras registadas (sensor instante: valor -> temperatura):\n");
    for (int i = 0; i < numeroLeituras; i++) {
        printf("%s %d: %3d -> %6.2f\n", sensoresLeitura[i], instantes[i],
               valores[i], temperaturas[i]);
    }
}

void apresentarEstatisticas(char sensoresLeitura[][MAX_SENSOR],
                            const int instantes[], const double temperaturas[],
                            int numeroLeituras) {
    for (int sensor = 0; sensor < NUM_SENSORES; sensor++) {
        int leituras = 0;
        double soma = 0.0, minimo = 0.0, maximo = 0.0;
        int instanteMinimo = 0, instanteMaximo = 0;

        for (int i = 0; i < numeroLeituras; i++) {
            if (strcmp(sensoresLeitura[i], SENSORES[sensor].identificador) != 0) {
                continue;
            }
            if (leituras == 0 || temperaturas[i] < minimo) {
                minimo = temperaturas[i];
                instanteMinimo = instantes[i];
            }
            if (leituras == 0 || temperaturas[i] > maximo) {
                maximo = temperaturas[i];
                instanteMaximo = instantes[i];
            }
            soma += temperaturas[i];
            leituras++;
        }

        if (leituras == 0) {
            continue;
        }

        double media = soma / leituras;
        double somaDesviosQuadrados = 0.0;
        for (int i = 0; i < numeroLeituras; i++) {
            if (strcmp(sensoresLeitura[i], SENSORES[sensor].identificador) == 0) {
                double desvio = temperaturas[i] - media;
                somaDesviosQuadrados += desvio * desvio;
            }
        }
        double desvioPadrao = sqrt(somaDesviosQuadrados / leituras);

        printf("\nSensor %s\n", SENSORES[sensor].identificador);
        printf("Número de valores lidos: %d\n", leituras);
        printf("Temperatura mínima: %9.2f (instante %d)\n", minimo, instanteMinimo);
        printf("Temperatura máxima: %9.2f (instante %d)\n", maximo, instanteMaximo);
        printf("Temperatura média:  %9.2f\n", media);
        printf("Desvio-padrão:      %9.2f\n", desvioPadrao);
    }
}

int main(void) {
    char sensoresLeitura[MAX_LEITURAS][MAX_SENSOR];
    int instantes[MAX_LEITURAS];
    int valores[MAX_LEITURAS];
    double temperaturas[MAX_LEITURAS];

    int numeroLeituras = lerLeituras(sensoresLeitura, instantes, valores,
                                     temperaturas, MAX_LEITURAS);
    apresentarLeituras(sensoresLeitura, instantes, valores, temperaturas,
                       numeroLeituras);
    apresentarEstatisticas(sensoresLeitura, instantes, temperaturas,
                           numeroLeituras);
    return 0;
}
