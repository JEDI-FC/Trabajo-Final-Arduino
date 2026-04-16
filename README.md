# Manual de referencia â€” Sistema de control de acceso
## EMPRESARIOTEC S.A. Â· Arduino Mega 2560 Â· SimulIDE-1.1.0-SR1

---

## 🚀 Cómo clonar y abrir la simulación

1. Clonar el repositorio:

```bash
git clone <URL_DEL_REPOSITORIO>
cd Trabajo-Final-Arduino
```

2. Para usar el archivo `SIMULACION1.sim1`, se requiere **SimulIDE 1.1.0**.

> Si usas otra versión, la simulación puede no abrir correctamente o presentar comportamientos distintos.

---

## ðŸ” ContraseÃ±as y PINs

| FunciÃ³n | Valor por defecto | Â¿Se puede cambiar? | MÃ©todo de cambio |
|---|---|---|---|
| PIN de acceso normal | `2436` | âœ… SÃ­ | Modo administrador (requiere conocer el PIN actual) |
| PIN de administrador | El mismo que el PIN de acceso (`2436` por defecto) | âœ… SÃ­ | Cambiar el PIN de acceso cambia tambiÃ©n el de administrador (son el mismo) |
| PIN para desactivar pÃ¡nico | El PIN de administrador actual | âœ… SÃ­ | Mismo mecanismo anterior |

> **Nota:** El PIN se guarda en la EEPROM del Arduino, por lo que persiste tras reinicios o apagados.

---

## ðŸŽ® Botones y sus acciones

### Teclado numÃ©rico (3Ã—4)

| BotÃ³n | AcciÃ³n en menÃº principal | AcciÃ³n en ingreso de PIN | AcciÃ³n en modo administrador |
|---|---|---|---|
| `0` â€“ `9` | Seleccionar mÃ©todo (`1` para PIN, `2` para biometrÃ­a) | Ingresar dÃ­gito correspondiente | Ingresar dÃ­gito correspondiente |
| `ENTER` (`S`) | (sin efecto directo) | Validar PIN ingresado | Confirmar paso actual |
| `BORRAR` (`B`) | PulsaciÃ³n larga (â‰¥ 2 s) â†’ activa pÃ¡nico | PulsaciÃ³n corta â†’ volver al menÃº Â· PulsaciÃ³n larga (â‰¥ 2 s) â†’ activa pÃ¡nico | Cancelar modo administrador |

### Botones especiales (panel frontal)

| BotÃ³n | MenÃº principal | Modo PIN | Modo biometrÃ­a | Modo pÃ¡nico |
|---|---|---|---|---|
| `FACIAL` (`F`) | Sin efecto | Sin efecto | Paso 2 de biometrÃ­a (pulsaciÃ³n larga 2 s) | Sin efecto |
| `HUELLA` (`Q`) | Sin efecto | Sin efecto | Paso 1 de biometrÃ­a (pulsaciÃ³n larga 2 s) | Sin efecto |
| `ENTER` (`S`) | Sin efecto | Validar PIN | Sin efecto | Validar PIN admin para desactivar |
| `BORRAR` (`B`) | PulsaciÃ³n larga (â‰¥ 2 s) â†’ activa pÃ¡nico | PulsaciÃ³n corta â†’ volver al menÃº Â· Larga â†’ pÃ¡nico | PulsaciÃ³n corta â†’ volver al menÃº Â· Larga â†’ pÃ¡nico | PulsaciÃ³n corta â†’ sin efecto (se desactiva con PIN) |

---

## ðŸ§© Combinaciones de botones

| CombinaciÃ³n | DuraciÃ³n necesaria | AcciÃ³n | Condiciones |
|---|---|---|---|
| `BORRAR` + `ENTER` | Mantener 3 segundos | Activar modo administrador | Solo en estado `MENU` (puerta cerrada, sin autenticaciÃ³n en curso) |
| `BORRAR` (solo) | Mantener 2 segundos | Activar alarma de pÃ¡nico manual | En cualquier estado (excepto bloqueo o pÃ¡nico ya activo) |

---

## â±ï¸ Acciones por pulsaciÃ³n larga

| BotÃ³n | Tiempo de pulsaciÃ³n | AcciÃ³n | RetroalimentaciÃ³n |
|---|---|---|---|
| `HUELLA` (`Q`) | 2 segundos continuos | ValidaciÃ³n biomÃ©trica exitosa (paso 1) | Barra de progreso en LCD, tonos progresivos, display 7-seg muestra segundos |
| `FACIAL` (`F`) | 2 segundos continuos | ValidaciÃ³n biomÃ©trica exitosa (paso 2) | Igual que arriba |
| `BORRAR` (`B`) | 2 segundos continuos | Activar alarma de pÃ¡nico | LCD muestra "Â¡ALARMA ACTIVADA!", LED rojo fijo, buzzer intermitente |
| `BORRAR` + `ENTER` | 3 segundos continuos | Entrar en modo administrador | Segundo display muestra letra `A`, LCD pide PIN actual |

---

## ðŸ“¡ Sensor ultrasÃ³nico (HC-SR04) â€” Acciones automÃ¡ticas

| Rango de distancia | AcciÃ³n | Condiciones | ConfirmaciÃ³n |
|---|---|---|---|
| < 100 cm | Alarma preventiva de proximidad | Estado `MENU` y puerta cerrada | LED rojo parpadeante, buzzer pitidos cortos |
| 200 â€“ 250 cm | Apertura automÃ¡tica de puerta (salida desde interior) | Puerta cerrada, sin autenticaciÃ³n en curso | Requiere 3 lecturas consecutivas en ese rango |
| 300 â€“ 350 cm | Cierre automÃ¡tico de puerta | Puerta abierta | Requiere 3 lecturas consecutivas en ese rango |

---

## ðŸ”„ Secuencias de autenticaciÃ³n

### OpciÃ³n 1: Acceso por PIN

1. En menÃº principal, presionar tecla `1`.
2. Ingresar 4 dÃ­gitos del PIN (mostrados como `*` en LCD).
3. Presionar `ENTER` (`S`).
4. Resultado:
   - **Correcto** â†’ acceso concedido, puerta se abre.
   - **Incorrecto** â†’ intentos restantes disminuyen (mÃ¡x. 3). Al tercer fallo, bloqueo de 60 segundos.

> El display de 7 segmentos muestra en todo momento los intentos restantes (3 â†’ 2 â†’ 1 â†’ bloqueo).

### OpciÃ³n 2: Acceso por biometrÃ­a simulada

1. En menÃº principal, presionar tecla `2`.
2. **Paso 1 â€” Huella:** Mantener presionado `HUELLA` (`Q`) durante 2 segundos completos.
   - Si se suelta antes â†’ se cancela y resta un intento biomÃ©trico.
3. **Paso 2 â€” Facial:** Mantener presionado `FACIAL` (`F`) durante 2 segundos completos.
4. Resultado:
   - **Ambos pasos completados** â†’ acceso concedido, puerta se abre.
   - **CancelaciÃ³n en cualquier paso** â†’ resta un intento biomÃ©trico (mÃ¡x. 3). Al tercer fallo, bloqueo de 60 segundos.

> En cualquier momento durante PIN o biometrÃ­a, una pulsaciÃ³n corta de `BORRAR` (`B`) cancela y regresa al menÃº sin consumir un intento.

---

## ðŸ”” Estados de alarma y bloqueo

| Estado | Disparador | DuraciÃ³n | Comportamiento | CÃ³mo salir |
|---|---|---|---|---|
| **Bloqueo de PIN** | 3 PINs incorrectos consecutivos | 60 segundos | LED rojo parpadeante, buzzer intermitente (cada 500 ms), LCD muestra cuenta regresiva, ambos displays 7-seg muestran decenas y unidades del tiempo restante | AutomÃ¡tico al cumplirse los 60 s |
| **Bloqueo biomÃ©trico** | 3 cancelaciones biomÃ©tricas consecutivas | 60 segundos | Igual que bloqueo de PIN | AutomÃ¡tico al cumplirse los 60 s |
| **Alarma de pÃ¡nico** | `BORRAR` sostenido â‰¥ 2 s | Indefinida | LED rojo fijo, buzzer rÃ¡pido (cada 300 ms), LCD muestra "Â¡ALARMA ACTIVADA!" y pide PIN | Ingresar PIN correcto + `ENTER` (`S`) |
| **Alarma de proximidad** | HC-SR04 detecta objeto < 100 cm | Mientras persista | LED rojo parpadeante, buzzer cortos, LCD muestra "Â¡ALERTA!" | Alejarse del sensor (> 100 cm) |
| **Recordatorio puerta abierta** | Puerta abierta > 15 segundos | Mientras persista | Buzzer intermitente cada 500 ms, segundo display 7-seg muestra `0` fijo | Cerrar la puerta (sensor 300â€“350 cm) |

---

## ðŸ—ï¸ Modo administrador â€” Cambio de PIN

| Paso | AcciÃ³n requerida | DescripciÃ³n |
|---|---|---|
| 1 â€” Activar modo | `BORRAR` + `ENTER` sostenido 3 s | Solo funciona en el menÃº principal con la puerta cerrada. El segundo display muestra `A`. |
| 2 â€” Verificar PIN actual | Ingresar PIN actual + `ENTER` | Si el PIN es incorrecto, se cancela el modo. |
| 3 â€” Nuevo PIN | Ingresar nuevo PIN (4 dÃ­gitos) + `ENTER` | Los dÃ­gitos se muestran como `*` en LCD. |
| 4 â€” Confirmar PIN | Repetir el nuevo PIN + `ENTER` | Si no coincide, vuelve al paso 3. |
| 5 â€” Guardado | AutomÃ¡tico | El nuevo PIN se escribe en la EEPROM y queda activo inmediatamente. |

> Para cancelar en cualquier paso: presionar `BORRAR` (`B`).

---

## ðŸ’¡ Displays de 7 segmentos â€” Resumen de uso

| SituaciÃ³n | Display 1 (pines 31â€“43) | Display 2 (pines 30â€“42) |
|---|---|---|
| MenÃº principal | `0` (apagado) | Apagado |
| Ingreso de PIN | Intentos restantes (`3`, `2`, `1`) | Apagado |
| BiometrÃ­a (hold) | Segundos transcurridos (`0` â†’ `1` â†’ `2`) | Apagado |
| Puerta abierta (â‰¤ 15 s) | Apagado | Cuenta regresiva del recordatorio (`9`â€¦`0`) |
| Bloqueo general (60 s) | Unidades del tiempo restante | Decenas del tiempo restante |
| Modo administrador | Apagado | Letra `A` |

---

## ðŸ”Œ Pines de conexiÃ³n (Arduino Mega 2560)

| Componente | Pin(es) |
|---|---|
| LCD IÂ²C (20Ã—4) | SDA = 20, SCL = 21 (direcciÃ³n `0x3E`) |
| Sensor HC-SR04 | Trig = 26, Echo = 28 |
| Servomotor (puerta) | 13 |
| Buzzer | 2 |
| LED rojo | A0 |
| LED verde | A1 |
| Display 7-seg 1 (aâ€“g) | 31, 33, 35, 37, 39, 41, 43 |
| Display 7-seg 2 (aâ€“g) | 30, 32, 34, 36, 38, 40, 42 |
| Teclado: dÃ­gito 7â€“9 | 3, 4, 5 |
| Teclado: dÃ­gito 4â€“6 | 6, 7, 8 |
| Teclado: dÃ­gito 1â€“3 | 9, 10, 11 |
| Teclado: dÃ­gito 0 | 12 |
| BotÃ³n FACIAL | A8 |
| BotÃ³n ENTER | A9 |
| BotÃ³n HUELLA | A10 |
| BotÃ³n BORRAR | A11 |


