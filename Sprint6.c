#include <stdio.h>
#include <string.h>
#include <math.h>

#define MAX_LEITURAS 100
#define MAX_LINHA 256
#define MAX_SENSOR 32
#define SENSOR_MIN 0
#define SENSOR_MAX 1023
#define TEMP_MIN -10.0
#define TEMP_MAX 190.0

/* Cada linha contém o identificador, o ganho e o desvio de um sensor. */
const char *SENSORES[] = {
    "TEMP1 260 -20",
    "TEMP2 250 -15",
    "TEMP3 240 -10"
};

int numeroSensores(void) {
    return (int)(sizeof(SENSORES) / sizeof(SENSORES[0]));
}

int obterDadosSensor(int indice, char identificador[], double *ganho,
                     double *desvio) {
    return sscanf(SENSORES[indice], "%31s %lf %lf",
                  identificador, ganho, desvio) == 3;
}

int procurarSensor(const char *identificador) {
    for (int i = 0; i < numeroSensores(); i++) {
        char nomeSensor[MAX_SENSOR];
        double ganho, desvio;
        if (obterDadosSensor(i, nomeSensor, &ganho, &desvio) &&
            strcmp(identificador, nomeSensor) == 0) {
            return i;
        }
    }
    return -1;
}

double sensorParaTemperatura(int indiceSensor, int valor) {
    char identificador[MAX_SENSOR];
    double ganho, desvio;
    obterDadosSensor(indiceSensor, identificador, &ganho, &desvio);
    return ganho * valor / 1023.0 + desvio;
}

int valorSensorValido(int valor) {
    return valor >= SENSOR_MIN && valor <= SENSOR_MAX;
}

int temperaturaValida(double temperatura) {
    return temperatura >= TEMP_MIN && temperatura <= TEMP_MAX;
}

int converterInteiro(const char *texto, int *valor) {
    char extra;
    return sscanf(texto, "%d%c", valor, &extra) == 1;
}

int leituraDuplicada(char sensores[][MAX_SENSOR], const int instantes[],
                     int numeroLeituras, const char *sensor, int instante) {
    for (int i = 0; i < numeroLeituras; i++) {
        if (strcmp(sensores[i], sensor) == 0 && instantes[i] == instante) {
            return 1;
        }
    }
    return 0;
}

void calcularEstatisticas(const double *temperaturas, int n, double *minimo,
                          double *maximo, double *media, double *desvioPadrao) {
    *minimo = *maximo = *media = *desvioPadrao = 0.0;
    if (n <= 0) {
        return;
    }

    *minimo = *maximo = temperaturas[0];
    double soma = 0.0;
    for (int i = 0; i < n; i++) {
        if (temperaturas[i] < *minimo) *minimo = temperaturas[i];
        if (temperaturas[i] > *maximo) *maximo = temperaturas[i];
        soma += temperaturas[i];
    }

    *media = soma / n;
    double somaDesviosQuadrados = 0.0;
    for (int i = 0; i < n; i++) {
        double desvio = temperaturas[i] - *media;
        somaDesviosQuadrados += desvio * desvio;
    }
    *desvioPadrao = sqrt(somaDesviosQuadrados / n);
}

int lerLeituras(char sensores[][MAX_SENSOR], int instantes[], int valores[],
                double temperaturas[], int maxLeituras) {
    char linha[MAX_LINHA];
    int numeroLeituras = 0;

    while (numeroLeituras < maxLeituras && fgets(linha, sizeof(linha), stdin)) {
        char *identificador = strtok(linha, " \t\r\n");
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

        int indiceSensor = procurarSensor(identificador);
        if (indiceSensor < 0) {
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

        double temperatura = sensorParaTemperatura(indiceSensor, valor);
        if (!temperaturaValida(temperatura)) {
            printf("Valor fora da gama\n");
            continue;
        }

        if (leituraDuplicada(sensores, instantes, numeroLeituras,
                             identificador, instante)) {
            printf("Leitura duplicada\n");
            continue;
        }

        printf("%.2f\n", temperatura);
        strcpy(sensores[numeroLeituras], identificador);
        instantes[numeroLeituras] = instante;
        valores[numeroLeituras] = valor;
        temperaturas[numeroLeituras] = temperatura;
        numeroLeituras++;
    }
    return numeroLeituras;
}

void apresentarLeituras(char sensores[][MAX_SENSOR], const int instantes[],
                        const int valores[], const double temperaturas[],
                        int numeroLeituras) {
    printf("\nLeituras registadas (sensor instante: valor -> temperatura):\n");
    for (int i = 0; i < numeroLeituras; i++) {
        printf("%s %d: %3d -> %6.2f\n", sensores[i], instantes[i],
               valores[i], temperaturas[i]);
    }
}

void apresentarEstatisticasPorSensor(char sensores[][MAX_SENSOR],
                                     const int instantes[],
                                     const double temperaturas[],
                                     int numeroLeituras) {
    for (int sensor = 0; sensor < numeroSensores(); sensor++) {
        char nomeSensor[MAX_SENSOR];
        double ganho, desvio;
        obterDadosSensor(sensor, nomeSensor, &ganho, &desvio);

        double temperaturasSensor[MAX_LEITURAS];
        double minimoSensor = 0.0, maximoSensor = 0.0;
        int instanteMinimo = 0, instanteMaximo = 0, leituras = 0;
        for (int i = 0; i < numeroLeituras; i++) {
            if (strcmp(sensores[i], nomeSensor) != 0) {
                continue;
            }
            if (leituras == 0 || temperaturas[i] < minimoSensor) {
                minimoSensor = temperaturas[i];
                instanteMinimo = instantes[i];
            }
            if (leituras == 0 || temperaturas[i] > maximoSensor) {
                maximoSensor = temperaturas[i];
                instanteMaximo = instantes[i];
            }
            temperaturasSensor[leituras++] = temperaturas[i];
        }

        if (leituras == 0) {
            continue;
        }

        double minimo, maximo, media, desvioPadrao;
        calcularEstatisticas(temperaturasSensor, leituras, &minimo, &maximo,
                             &media, &desvioPadrao);
        printf("\nSensor %s\n", nomeSensor);
        printf("Número de valores lidos: %d\n", leituras);
        printf("Temperatura mínima: %9.2f (instante %d)\n",
               minimo, instanteMinimo);
        printf("Temperatura máxima: %9.2f (instante %d)\n",
               maximo, instanteMaximo);
        printf("Temperatura média:  %9.2f\n", media);
        printf("Desvio-padrão:      %9.2f\n", desvioPadrao);
    }
}

int main(void) {
    char sensores[MAX_LEITURAS][MAX_SENSOR];
    int instantes[MAX_LEITURAS];
    int valores[MAX_LEITURAS];
    double temperaturas[MAX_LEITURAS];

    int numeroLeituras = lerLeituras(sensores, instantes, valores,
                                     temperaturas, MAX_LEITURAS);
    apresentarLeituras(sensores, instantes, valores, temperaturas,
                       numeroLeituras);
    apresentarEstatisticasPorSensor(sensores, instantes, temperaturas,
                                    numeroLeituras);
    return 0;
}
