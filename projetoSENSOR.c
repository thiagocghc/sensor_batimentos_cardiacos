#include "mbed.h"
#include <float.h>
#include <ctime>
#include <time.h>

DigitalOut myled(LED1);
Serial com(USBTX, USBRX);
AnalogIn sensor(p20);
Ticker tic_tac; //para acionar a gravacao do arquivo
LocalFileSystem local("local");
FILE *arq; //ponteiro para o arquivo medidas.txt
Timer t; //contador do tempo decorrido (batimentos cardiacos)


#define AMOSTRAS 20 //capturar 20 amostras de leitura
#define VERIFICA_ONDA 10 //constante para verificar 10x se a onda realmente está subindo
#define LIMITE_BATIDAS 10 //
#define QTDE_BAT 15  //amostragem para tirar a média de batimentos
#define MEDIA_BATIDAS 4
int sensorPin = 0;
float leituras[AMOSTRAS], batidas[QTDE_BAT], armazenaBPM[MEDIA_BATIDAS];
float somaLeituras, somaBPM, leituraAtual, valorSensor, inicioTempo, ultimaLeitura, valorBPM, bpm;
long int tempoAtual, indiceLeituras, indiceBPM, ultimaBatida;
int mudanca_onda, n;
bool SUBIDA;//detecta subida na onda gerada

char dateTime;
//variáveis para armazenar a hora
char getData(){
    time_t seconds = time(NULL);
    tm* timeinfo = localtime(&seconds);
    char buffer[80];
    strftime(buffer, 80, "%Y-%m-%d %H:%M:%S",timeinfo);
    
    return *buffer;
}


void save_data(){	
    //t.stop();//para a contagem de tempo

    com.printf("salvando dados... \n");//imprime na saída Serial
    com.printf("sinal Recebido: %f \n",leituraAtual);//imprime na saída Serial
    //com.printf("tempo decorrido: %f \n",ultima_batida);//quantidade de batidas registradas em 5seg
    com.printf("bpm: %.2f \n",valorBPM);//quantidade de batidas registradas em 5seg
    com.printf("Logtime: %s",dateTime);//exibe a data e hora do informação coletada

    if ((arq=fopen("/local/batimentos.txt","a")) != NULL) {
          //armazenar a medida de tempo no arquivo txt
            fprintf(arq,"sinal recebido: %5.1f \n",leituraAtual);
            fprintf(arq,"bpm: %.2f \n\n",valorBPM);
            fprintf(arq,"Logtime: %s",dateTime);

        }
        fclose(arq);

    //tic_tac.detach();
}

int main() {

   com.baud(115200);
   com.printf("Iniciando... \n");//imprime na saída Serial

  for(int i = 0; i < AMOSTRAS; i++){
    leituras[i] = 0;//inicializando os vetores zerados
  }

  for(int i = 0; i < MEDIA_BATIDAS; i++){
    armazenaBPM[i] = 0;//inicializando os vetores zerados
  }

  for(int i = 0; i < QTDE_BAT; i++){
    batidas[i] = FLT_MAX;//inicializando os vetores zerados
  }

    somaLeituras = 0;
    indiceLeituras = 0;
    somaBPM = 0;
    indiceBPM = 0;

    //INICIA A CONFIGURACAO DO RELÓGIO
    set_time(0);
    dateTime = getData();

    //INICIA A CONTAGEM DE TMEPO
    t.start();
    tic_tac.attach(&save_data,5.0);

  while(1) {
        n = 0;
        inicioTempo = t.read_ms();//testando _ms _us
        valorSensor = 0.;
        do{
            valorSensor += (sensor.read_u16()/100.00);//leitura do sensor
            n++;
            tempoAtual = t.read_ms();
        }while(tempoAtual - inicioTempo < 16.6667);  
        valorSensor /= n;  //obtemos a media de leitura
        
        somaLeituras -= leituras[indiceLeituras]; //subtrair o valor atual da soma
        somaLeituras += valorSensor; //recebe o valor da leitura atual para somar
        leituras[indiceLeituras] = valorSensor; //adiciona o valor lido no vetor de leituras
        
        leituraAtual = somaLeituras / AMOSTRAS;
        
        if (leituraAtual > ultimaLeitura && leituraAtual-ultimaLeitura < LIMITE_BATIDAS){
            mudanca_onda++;
            if (!SUBIDA && mudanca_onda > VERIFICA_ONDA){
            SUBIDA = true;
            batidas[0] =  t.read_ms() - ultimaBatida;
            ultimaBatida = t.read_ms();

            float somaBatidas = 0;
            for(int i = 0; i < QTDE_BAT; i++) somaBatidas += batidas[i];
            bpm = QTDE_BAT*60000.0/somaBatidas;

            somaBPM -= armazenaBPM[indiceBPM];
            somaBPM += bpm;
            armazenaBPM[indiceBPM++] = bpm;
            indiceBPM %= MEDIA_BATIDAS;
            valorBPM = somaBPM/MEDIA_BATIDAS;
            
            com.printf("BPM:...: %f \n",valorBPM);//imprime na saída Serial
            //com.printf("Logtime: %02d/%02d/%d\n", day, month, year);
            
            for(int i = QTDE_BAT-1; i>0; i--) batidas[i] = batidas[i-1];
            }
        }
        else{
            SUBIDA = false;
            mudanca_onda = 0;
        }
        ultimaLeitura = leituraAtual;
        indiceLeituras++;
        indiceLeituras %= AMOSTRAS;//atualiza o índice do vetor de leituras
        }
}
