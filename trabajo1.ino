// ================================================================
//  SISTEMA DE CONTROL DE ACCESO - EMPRESARIOTEC S.A.
//  Plataforma : Arduino Mega 2560
//  Simulador  : SimulIDE-1.1.0-SR1
//  Sensor de temperatura: DHT11 en pin 46
// ================================================================

#include <LiquidCrystal_AIP31068_I2C.h>
#include <Wire.h>
#include <Servo.h>
#include <EEPROM.h>
#include "DHT.h"

#define DHTPIN 46
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

#define TRIG_PIN    26
#define ECHO_PIN    28
#define SERVO_PIN   13
#define BUZZER_PIN   2
#define LED_ROJO    A0
#define LED_VERDE   A1

#define SEG1_A 31
#define SEG1_B 33
#define SEG1_C 35
#define SEG1_D 37
#define SEG1_E 39
#define SEG1_F 41
#define SEG1_G 43

#define SEG2_A 30
#define SEG2_B 32
#define SEG2_C 34
#define SEG2_D 36
#define SEG2_E 38
#define SEG2_F 40
#define SEG2_G 42

#define BTN_7  3
#define BTN_8  4
#define BTN_9  5
#define BTN_4  6
#define BTN_5  7
#define BTN_6  8
#define BTN_1  9
#define BTN_2  10
#define BTN_3  11
#define BTN_0  12

#define BTN_FACIAL A8
#define BTN_ENTER  A9
#define BTN_HUELLA A10
#define BTN_BORRAR A11
#define BTN_CANCEL 50
#define BTN_ADMIN  51

// ================================================================
// CONSTANTES
// ================================================================
const char* DEFAULT_PIN       = "2436";
char         PIN_ACTUAL[5]     = "2436";
#define      EEPROM_PIN_ADDR   0

const int    DIST_PROXIMIDAD   = 100;
const int    DIST_SALIDA_MIN   = 200;
const int    DIST_SALIDA_MAX   = 250;
const int    DIST_CIERRE_MIN   = 300;
const int    DIST_CIERRE_MAX   = 350;
const int    LECTURAS_REQ      = 3;

const unsigned long TIEMPO_MAX_ABIERTA = 15000;
const unsigned long INTERVALO_ALARMA   =   500;
const unsigned long TIEMPO_BLOQUEO     = 60000;
const unsigned long TIEMPO_PANICO      =  2000;  // BORRAR >= 2s = pánico

// ================================================================
// OBJETOS
// ================================================================
LiquidCrystal_AIP31068_I2C lcd(0x3E, 20, 4);
Servo servoPuerta;

// ================================================================
// ESTADOS
// ================================================================
enum EstadoSistema {
  ESTADO_MENU,
  ESTADO_PIN_INGRESO,
  ESTADO_BIOMETRIA_HUELLA,
  ESTADO_BIOMETRIA_FACIAL,
  ESTADO_ACCESO_CONCEDIDO,
  ESTADO_BLOQUEO_GENERAL,
  ESTADO_PANICO
};
EstadoSistema estado = ESTADO_MENU;

char  claveIngresada[5] = "";
int   digitosIngresados = 0;
int   intentosPIN       = 3;
int   intentosBiometria = 3;
bool  puertaAbierta     = false;
int   lecturasConsec    = 0;

unsigned long tiempoApertura           = 0;
bool          alarmaRecordatorioActiva = false;
unsigned long ultimaAlarma             = 0;
unsigned long tiempoInicioBloqueo      = 0;

bool      modoAdmin  = false;
enum AdminStep { ADMIN_VERIF_PIN, ADMIN_NEW_PIN, ADMIN_CONFIRM_PIN };
AdminStep adminStep  = ADMIN_VERIF_PIN;
char      nuevoPIN[5]     = "";
char      confirmarPIN[5] = "";
int       digitosAdmin    = 0;

// Variables para el DHT11
unsigned long lastTempRead = 0;
float lastTemperature = 0.0;

// ================================================================
// 7 SEGMENTOS
// ================================================================
const bool SEG_PAT[10][7] = {
  {1,1,1,1,1,1,0},{0,1,1,0,0,0,0},{1,1,0,1,1,0,1},{1,1,1,1,0,0,1},
  {0,1,1,0,0,1,1},{1,0,1,1,0,1,1},{1,0,1,1,1,1,1},{1,1,1,0,0,0,0},
  {1,1,1,1,1,1,1},{1,1,1,1,0,1,1}
};
const bool SEG_PAT_A[7] = {1,1,1,0,1,1,1};

void mostrar7Seg1(int d) {
  if (d<0||d>9) d=0;
  digitalWrite(SEG1_A,SEG_PAT[d][0]); digitalWrite(SEG1_B,SEG_PAT[d][1]);
  digitalWrite(SEG1_C,SEG_PAT[d][2]); digitalWrite(SEG1_D,SEG_PAT[d][3]);
  digitalWrite(SEG1_E,SEG_PAT[d][4]); digitalWrite(SEG1_F,SEG_PAT[d][5]);
  digitalWrite(SEG1_G,SEG_PAT[d][6]);
}
void mostrar7Seg2Digito(int d) {
  if (d<0||d>9) {
    digitalWrite(SEG2_A,LOW);digitalWrite(SEG2_B,LOW);digitalWrite(SEG2_C,LOW);
    digitalWrite(SEG2_D,LOW);digitalWrite(SEG2_E,LOW);digitalWrite(SEG2_F,LOW);
    digitalWrite(SEG2_G,LOW); return;
  }
  digitalWrite(SEG2_A,SEG_PAT[d][0]); digitalWrite(SEG2_B,SEG_PAT[d][1]);
  digitalWrite(SEG2_C,SEG_PAT[d][2]); digitalWrite(SEG2_D,SEG_PAT[d][3]);
  digitalWrite(SEG2_E,SEG_PAT[d][4]); digitalWrite(SEG2_F,SEG_PAT[d][5]);
  digitalWrite(SEG2_G,SEG_PAT[d][6]);
}
void mostrar7Seg2LetraA() {
  digitalWrite(SEG2_A,SEG_PAT_A[0]); digitalWrite(SEG2_B,SEG_PAT_A[1]);
  digitalWrite(SEG2_C,SEG_PAT_A[2]); digitalWrite(SEG2_D,SEG_PAT_A[3]);
  digitalWrite(SEG2_E,SEG_PAT_A[4]); digitalWrite(SEG2_F,SEG_PAT_A[5]);
  digitalWrite(SEG2_G,SEG_PAT_A[6]);
}
void apagar7Seg2() {
  digitalWrite(SEG2_A,LOW);digitalWrite(SEG2_B,LOW);digitalWrite(SEG2_C,LOW);
  digitalWrite(SEG2_D,LOW);digitalWrite(SEG2_E,LOW);digitalWrite(SEG2_F,LOW);
  digitalWrite(SEG2_G,LOW);
}

// ================================================================
// BUZZER
// ================================================================
void tonoTecla()  { tone(BUZZER_PIN,1200,40); }
void tonoOK()     { tone(BUZZER_PIN,1047,100);delay(130);tone(BUZZER_PIN,1319,100);delay(130);tone(BUZZER_PIN,1568,250);delay(260);noTone(BUZZER_PIN); }
void tonoError()  { tone(BUZZER_PIN,330,400);delay(430);tone(BUZZER_PIN,220,500);delay(510);noTone(BUZZER_PIN); }
void tonoCierre() { tone(BUZZER_PIN,800,80);delay(120);tone(BUZZER_PIN,600,80);delay(100);noTone(BUZZER_PIN); }
void tonoInicio() { tone(BUZZER_PIN,880,150);delay(200);tone(BUZZER_PIN,1108,150);delay(200);tone(BUZZER_PIN,1760,300);delay(350);noTone(BUZZER_PIN); }

// ================================================================
// SR04
// ================================================================
long medirDistancia() {
  digitalWrite(TRIG_PIN,LOW); delayMicroseconds(2);
  digitalWrite(TRIG_PIN,HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN,LOW);
  long dur = pulseIn(ECHO_PIN,HIGH,35000UL);
  if (dur==0) return -1;
  return (dur*17L)/1000;
}

// ================================================================
// TEMPERATURA DHT11
// ================================================================
float leerTemperaturaDHT() {
  float t = dht.readTemperature();
  if (isnan(t)) return lastTemperature;  // si hay error, devuelve la última válida
  lastTemperature = t;
  return t;
}

// ================================================================
// LCD – PANTALLAS
// ================================================================
void pantallaMenu() {
  lcd.clear();
  // Línea 0: Título a la izquierda, temperatura a la derecha (sin solapar)
  lcd.setCursor(0,0);
  lcd.print(F("EMPRESARIOTEC   "));  // 13 letras + 3 espacios = 16
  float t = leerTemperaturaDHT();
  lcd.setCursor(15,0);               // columna 15 (de 0 a 19)
  lcd.print(t, 1);
  lcd.print((char)223);              // símbolo de grado
  
  // Línea 1: Mensaje centrado o alineado
  lcd.setCursor(0,1);
  lcd.print(F("SELECCIONE METODO:"));
  
  // Línea 2: Opción PIN (con limpieza total)
  lcd.setCursor(0,2);
  lcd.print("                    "); // 20 espacios
  lcd.setCursor(0,2);
  lcd.print(F("[1] PIN            "));
  
  // Línea 3: Opción BIOMETRIA (con limpieza total)
  lcd.setCursor(0,3);
  lcd.print("                    ");
  lcd.setCursor(0,3);
  lcd.print(F("[2] BIOMETRIA      "));
  
  mostrar7Seg1(0);
}

void pantallaPINIngreso() {
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(F(" MODO PIN           "));
  lcd.setCursor(0,1); lcd.print(F(" Ingrese 4 digitos  "));
  lcd.setCursor(0,2); lcd.print(F("Clave:[    ] ENTER=S"));
  lcd.setCursor(0,3);
  char buf[21];
  snprintf(buf,sizeof(buf),"Int:%d/3 B=Borrar",intentosPIN);
  lcd.print(buf);
  actualizarClaveLCD();
  mostrar7Seg1(intentosPIN);
}

void actualizarClaveLCD() {
  lcd.setCursor(7,2);
  for (int i=0;i<4;i++) lcd.print(i<digitosIngresados?'*':' ');
}

void pantallaBiometria(const char* paso) {
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(F(" MODO BIOMETRIA     "));
  lcd.setCursor(0,1);
  char buf[21]; snprintf(buf,sizeof(buf)," Paso: %-13s",paso);
  lcd.print(buf);
  lcd.setCursor(0,2); lcd.print(F("C=Cancelar  Mant. 2s"));
  lcd.setCursor(0,3); lcd.print(F(" [----------] 0/2 s "));
}

void pantallaAccesoConcedido() {
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(F(" EMPRESARIOTEC S.A. "));
  lcd.setCursor(0,1); lcd.print(F("**ACCESO CONCEDIDO**"));
  lcd.setCursor(0,2); lcd.print(F("  Bienvenido al     "));
  lcd.setCursor(0,3); lcd.print(F("  area restringida  "));
}

void pantallaBloqueo(int restante) {
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(F(" SISTEMA BLOQUEADO  "));
  lcd.setCursor(0,1); lcd.print(F(" Demasiados intentos"));
  char buf[21]; snprintf(buf,sizeof(buf)," Espere: %3d segundos",restante);
  lcd.setCursor(0,2); lcd.print(buf);
  lcd.setCursor(0,3); lcd.print(F(" ALARMA ACTIVA      "));
}

void pantallaPanico() {
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(F(" !!ALARMA ACTIVADA! "));
  lcd.setCursor(0,1); lcd.print(F("   PANICO MANUAL    "));
  lcd.setCursor(0,2); lcd.print(F(" Ingrese PIN para   "));
  lcd.setCursor(0,3); lcd.print(F(" desactivar alarma  "));
}

void pantallaProximidad() {
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(F(" !ALERTA!           "));
  lcd.setCursor(0,1); lcd.print(F(" Proximidad detect. "));
  lcd.setCursor(0,2); lcd.print(F(" Alejese o autent.  "));
  lcd.setCursor(0,3); lcd.print(F("                    "));
}

// ================================================================
// CONTROL DE PUERTA
// ================================================================
void abrirPuerta() {
  servoPuerta.write(90);
  puertaAbierta = true;
  digitalWrite(LED_VERDE,HIGH); digitalWrite(LED_ROJO,LOW);
  tonoOK();
  pantallaAccesoConcedido(); delay(1000);
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(F(" EMPRESARIOTEC S.A. "));
  lcd.setCursor(0,1); lcd.print(F("** PUERTA ABIERTA **"));
  lcd.setCursor(0,2); lcd.print(F(" Alejese del sensor "));
  lcd.setCursor(0,3); lcd.print(F(" para cerrar puerta "));
  tiempoApertura = millis(); alarmaRecordatorioActiva = false; ultimaAlarma = 0;
}

void cerrarPuerta() {
  tonoCierre(); servoPuerta.write(0);
  puertaAbierta = false; digitalWrite(LED_VERDE,LOW);
  alarmaRecordatorioActiva = false; apagar7Seg2();
  reiniciarSistema(); delay(500); pantallaMenu();
}

void reiniciarSistema() {
  estado = ESTADO_MENU; digitosIngresados = 0; claveIngresada[0]='\0';
  intentosPIN = 3; intentosBiometria = 3; mostrar7Seg1(0);
  digitalWrite(LED_ROJO,LOW); digitalWrite(LED_VERDE,LOW);
}

// ================================================================
// VERIFICACIÓN BIOMÉTRICA (hold 2 s)
// ================================================================
bool verificarBiometrico(int pin, const char* tipo) {
  if (digitalRead(pin)!=LOW) return false;
  delay(50);
  if (digitalRead(pin)!=LOW) return false;

  pantallaBiometria(tipo);
  mostrar7Seg1(0);
  int segAnterior = -1;
  unsigned long inicio = millis();

  while (digitalRead(pin)==LOW) {
    unsigned long t = millis()-inicio;
    int seg = (int)(t/1000); if (seg>2) seg=2;

    if (seg!=segAnterior) {
      segAnterior = seg;
      mostrar7Seg1(seg);
      int freqs[] = {800,1200,1800};
      tone(BUZZER_PIN,freqs[seg],80);
      char barra[11]; int llenos=seg*5;
      for (int i=0;i<10;i++) barra[i]=(i<llenos)?'#':'-';
      barra[10]='\0';
      lcd.setCursor(0,3);
      char linea[21]; snprintf(linea,sizeof(linea)," [%s] %d/2 s ",barra,seg);
      lcd.print(linea);
    }
    if (t>=2000UL) {
      while(digitalRead(pin)==LOW);
      mostrar7Seg1(0); noTone(BUZZER_PIN);
      return true;
    }
    delay(10);
  }
  noTone(BUZZER_PIN); mostrar7Seg1(0);
  tone(BUZZER_PIN,400,150);
  lcd.setCursor(0,2); lcd.print(F(" Soltado muy pronto "));
  lcd.setCursor(0,3); lcd.print(F(" Intente de nuevo   "));
  delay(1200);
  return false;
}

// ================================================================
// LECTURA DE BOTÓN CON DEBOUNCE
// ================================================================
bool leerBoton(int pin) {
  if (digitalRead(pin)==LOW) {
    delay(50);
    if (digitalRead(pin)==LOW) {
      unsigned long t=millis();
      while(digitalRead(pin)==LOW && (millis()-t)<2000);
      return true;
    }
  }
  return false;
}

// ================================================================
// MONITOREO SR04
// ================================================================
void monitorearSR04() {
  long dist = medirDistancia();
  if (dist<0) return;

  if (!puertaAbierta && estado!=ESTADO_PANICO && estado!=ESTADO_BLOQUEO_GENERAL) {
    if (dist>=DIST_SALIDA_MIN && dist<=DIST_SALIDA_MAX) {
      lecturasConsec++;
      if (lecturasConsec>=LECTURAS_REQ) { lecturasConsec=0; estado=ESTADO_ACCESO_CONCEDIDO; abrirPuerta(); }
    } else { lecturasConsec=0; }
  }

  if (puertaAbierta) {
    if (dist>=DIST_CIERRE_MIN && dist<=DIST_CIERRE_MAX) {
      lecturasConsec++;
      if (lecturasConsec>=LECTURAS_REQ) { lecturasConsec=0; cerrarPuerta(); }
    } else { lecturasConsec=0; }
  }

  if (estado==ESTADO_MENU && !puertaAbierta) {
    static unsigned long tiempoProx=0; static bool mostrandoProx=false;
    if (dist>0 && dist<DIST_PROXIMIDAD) {
      if (!mostrandoProx) { pantallaProximidad(); mostrandoProx=true; tiempoProx=millis(); }
      if (millis()-tiempoProx>500) { digitalWrite(LED_ROJO,!digitalRead(LED_ROJO)); tone(BUZZER_PIN,400,100); tiempoProx=millis(); }
    } else {
      if (mostrandoProx) { digitalWrite(LED_ROJO,LOW); noTone(BUZZER_PIN); pantallaMenu(); mostrandoProx=false; }
    }
  }
}

// ================================================================
// RECORDATORIO PUERTA ABIERTA
// ================================================================
void verificarRecordatorioPuerta() {
  if (!puertaAbierta) return;
  unsigned long ahora = millis();
  unsigned long trans = ahora-tiempoApertura;
  if (trans<TIEMPO_MAX_ABIERTA) {
    int seg=(TIEMPO_MAX_ABIERTA-trans)/1000;
    mostrar7Seg1(seg%10);        // unidades → display derecho  (SEG1)
    mostrar7Seg2Digito(seg/10);  // decenas  → display izquierdo (SEG2)
  } else {
    if (!alarmaRecordatorioActiva) { alarmaRecordatorioActiva=true; ultimaAlarma=ahora; }
    if (ahora-ultimaAlarma>=INTERVALO_ALARMA) { tone(BUZZER_PIN,800,100); ultimaAlarma=ahora; }
    mostrar7Seg2Digito(0);
  }
}

// ================================================================
// MODO ADMINISTRADOR (Con Botón ADMIN y Botón CANCEL)
// ================================================================
void procesarModoAdmin() {
  // Activar modo admin con el nuevo botón
  if (leerBoton(BTN_ADMIN)) {
    if (!modoAdmin && estado==ESTADO_MENU && !puertaAbierta) {
      modoAdmin=true; adminStep=ADMIN_VERIF_PIN; digitosAdmin=0; claveIngresada[0]='\0';
      mostrar7Seg2LetraA(); pantallaAdminVerificar();
      return;
    }
  }
  
  if (!modoAdmin) return;

  // Botón CANCEL para salir del modo administrador
  if (leerBoton(BTN_CANCEL)) { 
      modoAdmin=false; apagar7Seg2(); pantallaAdminCancelado(); pantallaMenu(); return; 
  }

  // Botón BORRAR funciona como Backspace
  if (leerBoton(BTN_BORRAR)) {
      if (digitosAdmin > 0) {
          digitosAdmin--;
          if(adminStep==ADMIN_VERIF_PIN) claveIngresada[digitosAdmin]='\0';
          else if(adminStep==ADMIN_NEW_PIN) nuevoPIN[digitosAdmin]='\0';
          else confirmarPIN[digitosAdmin]='\0';
          actualizarClaveAdminLCD(); tonoTecla();
      }
  }

  // Ingreso Numérico
  if (digitosAdmin<4) {
    int dig=-1;
    if(leerBoton(BTN_0))dig=0; else if(leerBoton(BTN_1))dig=1; else if(leerBoton(BTN_2))dig=2;
    else if(leerBoton(BTN_3))dig=3; else if(leerBoton(BTN_4))dig=4; else if(leerBoton(BTN_5))dig=5;
    else if(leerBoton(BTN_6))dig=6; else if(leerBoton(BTN_7))dig=7; else if(leerBoton(BTN_8))dig=8;
    else if(leerBoton(BTN_9))dig=9;
    if (dig>=0) {
      if(adminStep==ADMIN_VERIF_PIN)    claveIngresada[digitosAdmin]='0'+dig;
      else if(adminStep==ADMIN_NEW_PIN) nuevoPIN[digitosAdmin]='0'+dig;
      else                              confirmarPIN[digitosAdmin]='0'+dig;
      digitosAdmin++;
      if(adminStep==ADMIN_VERIF_PIN) claveIngresada[digitosAdmin]='\0';
      actualizarClaveAdminLCD(); tonoTecla();
    }
  }
  
  // Procesar confirmaciones
  if (leerBoton(BTN_ENTER)) {
    if (adminStep==ADMIN_VERIF_PIN && digitosAdmin==4) {
      if (strcmp(claveIngresada,PIN_ACTUAL)==0) { adminStep=ADMIN_NEW_PIN; pantallaAdminNuevoPIN(); }
      else { lcd.setCursor(0,3);lcd.print(F("PIN INCORRECTO!    "));tonoError();delay(1500);modoAdmin=false;apagar7Seg2();pantallaMenu(); }
    } else if (adminStep==ADMIN_NEW_PIN && digitosAdmin==4) {
      nuevoPIN[4]='\0'; adminStep=ADMIN_CONFIRM_PIN; pantallaAdminConfirmarPIN();
    } else if (adminStep==ADMIN_CONFIRM_PIN && digitosAdmin==4) {
      confirmarPIN[4]='\0';
      if (strcmp(nuevoPIN,confirmarPIN)==0) {
        for(int i=0;i<4;i++) EEPROM.write(EEPROM_PIN_ADDR+i,nuevoPIN[i]);
        EEPROM.write(EEPROM_PIN_ADDR+4,'\0'); strcpy(PIN_ACTUAL,nuevoPIN);
        pantallaAdminExito(); modoAdmin=false; apagar7Seg2(); pantallaMenu();
      } else { lcd.setCursor(0,3);lcd.print(F("No coinciden!      "));tonoError();delay(1500);adminStep=ADMIN_NEW_PIN;pantallaAdminNuevoPIN(); }
    }
  }
}

void pantallaAdminVerificar() {
  lcd.clear(); lcd.setCursor(0,0);lcd.print(F(" MODO ADMINISTRADOR "));
  lcd.setCursor(0,1);lcd.print(F(" Ingrese PIN actual "));
  lcd.setCursor(0,2);lcd.print(F("Clave:[    ] ENTER=S"));
  actualizarClaveAdminLCD(); lcd.setCursor(0,3);lcd.print(F("C=Cancel  B=Borrar  "));
}
void actualizarClaveAdminLCD() { lcd.setCursor(7,2); for(int i=0;i<4;i++) lcd.print(i<digitosAdmin?'*':' '); }
void pantallaAdminNuevoPIN() {
  lcd.clear(); lcd.setCursor(0,0);lcd.print(F(" MODO ADMINISTRADOR "));
  lcd.setCursor(0,1);lcd.print(F(" Ingrese NUEVO PIN  "));
  lcd.setCursor(0,2);lcd.print(F("Clave:[    ] ENTER=S"));
  digitosAdmin=0; nuevoPIN[0]='\0'; actualizarClaveAdminLCD();
  lcd.setCursor(0,3);lcd.print(F("C=Cancel  B=Borrar  "));
}
void pantallaAdminConfirmarPIN() {
  lcd.clear(); lcd.setCursor(0,0);lcd.print(F(" MODO ADMINISTRADOR "));
  lcd.setCursor(0,1);lcd.print(F(" Confirme NUEVO PIN "));
  lcd.setCursor(0,2);lcd.print(F("Clave:[    ] ENTER=S"));
  digitosAdmin=0; confirmarPIN[0]='\0'; actualizarClaveAdminLCD();
  lcd.setCursor(0,3);lcd.print(F("C=Cancel  B=Borrar  "));
}
void pantallaAdminExito() {
  lcd.clear(); lcd.setCursor(0,0);lcd.print(F(" MODO ADMINISTRADOR "));
  lcd.setCursor(0,1);lcd.print(F(" PIN ACTUALIZADO    "));
  lcd.setCursor(0,2);lcd.print(F(" Nuevo PIN guardado "));
  lcd.setCursor(0,3);lcd.print(F("                    "));
  tonoOK(); delay(2000);
}
void pantallaAdminCancelado() {
  lcd.clear(); lcd.setCursor(0,0);lcd.print(F(" MODO ADMINISTRADOR "));
  lcd.setCursor(0,1);lcd.print(F(" Operacion cancelada"));
  lcd.setCursor(0,2);lcd.print(F("                    "));
  lcd.setCursor(0,3);lcd.print(F("                    "));
  tonoError(); delay(1500);
}

// ================================================================
// SETUP
// ================================================================
void setup() {
  Serial.begin(9600);
  Wire.begin(); lcd.init();
  dht.begin();   // Inicializar sensor DHT11
  
  char ep[5]; for(int i=0;i<4;i++) ep[i]=EEPROM.read(EEPROM_PIN_ADDR+i); ep[4]='\0';
  if(ep[0]>='0'&&ep[0]<='9') strcpy(PIN_ACTUAL,ep);
  else { strcpy(PIN_ACTUAL,DEFAULT_PIN); for(int i=0;i<4;i++) EEPROM.write(EEPROM_PIN_ADDR+i,DEFAULT_PIN[i]); EEPROM.write(EEPROM_PIN_ADDR+4,'\0'); }

  pinMode(TRIG_PIN,OUTPUT); pinMode(ECHO_PIN,INPUT);
  servoPuerta.attach(SERVO_PIN); servoPuerta.write(0);
  pinMode(BUZZER_PIN,OUTPUT);
  pinMode(LED_ROJO,OUTPUT);  digitalWrite(LED_ROJO,LOW);
  pinMode(LED_VERDE,OUTPUT); digitalWrite(LED_VERDE,LOW);

  int s1[]={SEG1_A,SEG1_B,SEG1_C,SEG1_D,SEG1_E,SEG1_F,SEG1_G};
  for(int i=0;i<7;i++) pinMode(s1[i],OUTPUT); mostrar7Seg1(0);
  int s2[]={SEG2_A,SEG2_B,SEG2_C,SEG2_D,SEG2_E,SEG2_F,SEG2_G};
  for(int i=0;i<7;i++) pinMode(s2[i],OUTPUT); apagar7Seg2();

  int nb[]={BTN_0,BTN_1,BTN_2,BTN_3,BTN_4,BTN_5,BTN_6,BTN_7,BTN_8,BTN_9};
  for(int i=0;i<10;i++) pinMode(nb[i],INPUT_PULLUP);
  
  pinMode(BTN_FACIAL,INPUT_PULLUP); 
  pinMode(BTN_ENTER,INPUT_PULLUP);
  pinMode(BTN_HUELLA,INPUT_PULLUP); 
  pinMode(BTN_BORRAR,INPUT_PULLUP);
  
  // Nuevos botones
  pinMode(BTN_CANCEL,INPUT_PULLUP);
  pinMode(BTN_ADMIN,INPUT_PULLUP);

  pantallaMenu(); tonoInicio();
  Serial.println(F("Sistema listo. Pulse 1=PIN  2=BIOMETRIA"));
}

// ================================================================
// LOOP PRINCIPAL
// ================================================================
void loop() {
  monitorearSR04();
  procesarModoAdmin();
  if (modoAdmin) { delay(100); return; }

  verificarRecordatorioPuerta();

  // ================================================================
  // BOTÓN CANCELAR -> Volver al menú
  // ================================================================
  if (leerBoton(BTN_CANCEL)) {
      if (estado == ESTADO_PIN_INGRESO || estado == ESTADO_BIOMETRIA_HUELLA || estado == ESTADO_BIOMETRIA_FACIAL) {
          reiniciarSistema();
          pantallaMenu();
          tonoTecla();
          Serial.println(F("CANCEL: volvio al menu."));
      }
  }

  // ================================================================
  // BOTÓN BORRAR
  //   Pulsación CORTA (< 2 s)  → Backspace (Borra 1 dígito)
  //   Pulsación LARGA (>= 2 s) → Activar pánico
  // ================================================================
  static unsigned long tBorrar     = 0;
  static bool          borrarDown  = false;
  static bool          panicYa     = false;

  if (digitalRead(BTN_BORRAR) == LOW) {
    if (!borrarDown) { borrarDown = true; tBorrar = millis(); panicYa = false; }
    // Umbral de pánico alcanzado mientras se sostiene
    if (!panicYa && (millis()-tBorrar >= TIEMPO_PANICO)) {
      panicYa = true;
      if (estado != ESTADO_PANICO && estado != ESTADO_BLOQUEO_GENERAL) {
        estado = ESTADO_PANICO;
        digitosIngresados = 0; claveIngresada[0] = '\0';
        pantallaPanico();
        digitalWrite(LED_ROJO, HIGH);
        Serial.println(F("*** ALARMA DE PANICO ***"));
      }
    }
  } else {
    if (borrarDown) {
      unsigned long dur = millis()-tBorrar;
      // Pulsación válida y corta → BACKSPACE
      if (!panicYa && dur >= 50 && dur < TIEMPO_PANICO) {
        if (estado == ESTADO_PIN_INGRESO) {
            if (digitosIngresados > 0) {
                digitosIngresados--;
                claveIngresada[digitosIngresados] = '\0';
                actualizarClaveLCD();
                tonoTecla();
                Serial.println(F("BORRAR: digito eliminado."));
            }
        }
      }
      borrarDown = false; panicYa = false;
    }
  }

  // ================================================================
  // ESTADO PÁNICO
  // ================================================================
  if (estado == ESTADO_PANICO) {
    static unsigned long lastBeep = 0;
    if (millis()-lastBeep > 300) { tone(BUZZER_PIN,800,100); lastBeep=millis(); }
    if (digitosIngresados < 4) {
      int dig=-1;
      if(leerBoton(BTN_0))dig=0; else if(leerBoton(BTN_1))dig=1;
      else if(leerBoton(BTN_2))dig=2; else if(leerBoton(BTN_3))dig=3;
      else if(leerBoton(BTN_4))dig=4; else if(leerBoton(BTN_5))dig=5;
      else if(leerBoton(BTN_6))dig=6; else if(leerBoton(BTN_7))dig=7;
      else if(leerBoton(BTN_8))dig=8; else if(leerBoton(BTN_9))dig=9;
      if (dig>=0) { claveIngresada[digitosIngresados++]='0'+dig; claveIngresada[digitosIngresados]='\0'; tonoTecla(); }
    }
    if (leerBoton(BTN_ENTER)) {
      if (digitosIngresados==4 && strcmp(claveIngresada,PIN_ACTUAL)==0) {
        noTone(BUZZER_PIN); digitalWrite(LED_ROJO,LOW);
        reiniciarSistema(); pantallaMenu();
        Serial.println(F("Panico desactivado."));
      } else { tonoError(); digitosIngresados=0; claveIngresada[0]='\0'; }
    }
    delay(50); return;
  }

  // ================================================================
  // ESTADO BLOQUEO GENERAL (60 s)
  // ================================================================
  if (estado == ESTADO_BLOQUEO_GENERAL) {
    unsigned long trans = millis()-tiempoInicioBloqueo;
    if (trans >= TIEMPO_BLOQUEO) {
      reiniciarSistema(); pantallaMenu();
      Serial.println(F("Bloqueo terminado."));
    } else {
      int rest = (TIEMPO_BLOQUEO-trans)/1000;
      pantallaBloqueo(rest);
      mostrar7Seg1(rest%10); mostrar7Seg2Digito(rest/10);
      static unsigned long lb=0;
      if (millis()-lb>500) { digitalWrite(LED_ROJO,!digitalRead(LED_ROJO)); tone(BUZZER_PIN,300,100); lb=millis(); }
    }
    delay(100); return;
  }

  if (puertaAbierta) { delay(100); return; }

  // ================================================================
  // MÁQUINA DE ESTADOS PRINCIPAL
  // ================================================================
  switch (estado) {

    case ESTADO_MENU:
      if (leerBoton(BTN_1)) {
        estado=ESTADO_PIN_INGRESO; digitosIngresados=0; claveIngresada[0]='\0';
        intentosPIN=3; pantallaPINIngreso();
        Serial.println(F("Modo PIN."));
      } else if (leerBoton(BTN_2)) {
        estado=ESTADO_BIOMETRIA_HUELLA; intentosBiometria=3;
        pantallaBiometria("HUELLA");
        Serial.println(F("Modo BIOMETRIA. Pulse HUELLA 2s."));
      }
      
      // ----- ACTUALIZACIÓN DE TEMPERATURA Y ALERTA POR CALOR -----
	  if (millis() - lastTempRead > 2000) {
	    lastTempRead = millis();
	    float temp = leerTemperaturaDHT();
	    // Limpiar área de temperatura (4 caracteres)
	    lcd.setCursor(15,0);
	    lcd.print("    ");
	    lcd.setCursor(15,0);
	    lcd.print(temp, 1);
	    lcd.print((char)223);
	  
	    if (temp > 40.0 && !puertaAbierta) {
	      static unsigned long lastBlink = 0;
	      if (millis() - lastBlink > 500) {
	        lastBlink = millis();
	        digitalWrite(LED_ROJO, !digitalRead(LED_ROJO));
	        tone(BUZZER_PIN, 1000, 200);
	      }
	    } else {
	      digitalWrite(LED_ROJO, LOW);
	      noTone(BUZZER_PIN);
	    }
	  }
      break;

    case ESTADO_PIN_INGRESO:
      if (digitosIngresados < 4) {
        int dig=-1;
        if(leerBoton(BTN_0))dig=0; else if(leerBoton(BTN_1))dig=1;
        else if(leerBoton(BTN_2))dig=2; else if(leerBoton(BTN_3))dig=3;
        else if(leerBoton(BTN_4))dig=4; else if(leerBoton(BTN_5))dig=5;
        else if(leerBoton(BTN_6))dig=6; else if(leerBoton(BTN_7))dig=7;
        else if(leerBoton(BTN_8))dig=8; else if(leerBoton(BTN_9))dig=9;
        if (dig>=0) {
          claveIngresada[digitosIngresados++]='0'+dig;
          claveIngresada[digitosIngresados]='\0';
          actualizarClaveLCD(); tonoTecla();
        }
      }
      if (leerBoton(BTN_ENTER)) {
        if (digitosIngresados==4) {
          if (strcmp(claveIngresada,PIN_ACTUAL)==0) {
            estado=ESTADO_ACCESO_CONCEDIDO; abrirPuerta();
          } else {
            intentosPIN--;
            tonoError();
            if (intentosPIN>0) {
              digitosIngresados=0; claveIngresada[0]='\0';
              pantallaPINIngreso();
              Serial.print(F("PIN incorrecto. Restantes: ")); Serial.println(intentosPIN);
            } else {
              estado=ESTADO_BLOQUEO_GENERAL; tiempoInicioBloqueo=millis();
              digitalWrite(LED_ROJO,HIGH);
              Serial.println(F("Bloqueo: 3 intentos fallidos."));
            }
          }
        } else { tone(BUZZER_PIN,400,100); lcd.setCursor(0,3); lcd.print(F("Ingrese 4 digitos!! ")); delay(1500); pantallaPINIngreso(); }
      }
      break;

    case ESTADO_BIOMETRIA_HUELLA:
      if (digitalRead(BTN_HUELLA) == LOW) {          
        if (verificarBiometrico(BTN_HUELLA,"HUELLA")) {
          estado=ESTADO_BIOMETRIA_FACIAL;
          pantallaBiometria("FACIAL");
          tone(BUZZER_PIN,1500,100);
          Serial.println(F("Huella OK -> FACIAL"));
        } else {
          intentosBiometria--;
          Serial.print(F("Huella fallida. Restantes: ")); Serial.println(intentosBiometria);
          if (intentosBiometria<=0) {
            estado=ESTADO_BLOQUEO_GENERAL; tiempoInicioBloqueo=millis(); digitalWrite(LED_ROJO,HIGH);
          } else {
            pantallaBiometria("HUELLA"); 
          }
        }
      }
      break;

    case ESTADO_BIOMETRIA_FACIAL:
      if (digitalRead(BTN_FACIAL) == LOW) {          
        if (verificarBiometrico(BTN_FACIAL,"FACIAL")) {
          estado=ESTADO_ACCESO_CONCEDIDO;
          abrirPuerta();
          Serial.println(F("Facial OK -> ACCESO CONCEDIDO"));
        } else {
          intentosBiometria--;
          Serial.print(F("Facial fallida. Restantes: ")); Serial.println(intentosBiometria);
          if (intentosBiometria<=0) {
            estado=ESTADO_BLOQUEO_GENERAL; tiempoInicioBloqueo=millis(); digitalWrite(LED_ROJO,HIGH);
          } else {
            pantallaBiometria("FACIAL");
          }
        }
      }
      break;

    case ESTADO_ACCESO_CONCEDIDO:
      delay(100); break;
  }

  delay(50);
}