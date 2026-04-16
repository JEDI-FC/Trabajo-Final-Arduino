# Manual de referencia - Sistema de control de acceso

## Contraseñas y PINs

| Función | Valor por defecto | ¿Se puede cambiar? | Método de cambio |
|---|---|---|---|
| PIN de acceso normal | `2436` | Sí | Modo administrador (requiere conocer el PIN actual) |
| PIN de administrador | El mismo que el PIN de acceso (`2436` por defecto) | Sí | Cambiar el PIN de acceso cambia también el de administrador (son el mismo) |
| PIN para desactivar pánico | El PIN de administrador actual | Sí | Mismo mecanismo anterior |

> **Nota:** El PIN se guarda en la EEPROM del Arduino, por lo que persiste tras reinicios o apagados.

---

## Botones y sus acciones

### Teclado numérico (3x4)

| Botón | Acción en menú principal | Acción en ingreso de PIN | Acción en modo administrador |
|---|---|---|---|
| `0` - `9` | Seleccionar método (`1` para PIN, `2` para biometría) | Ingresar dígito correspondiente | Ingresar dígito correspondiente |
| `ENTER` (`S`) | (sin efecto directo) | Validar PIN ingresado | Confirmar paso actual |
| `BORRAR` (`B`) | Pulsación larga (>= 2 s) -> activa pánico | Pulsación corta -> volver al menú. Pulsación larga (>= 2 s) -> activa pánico | Cancelar modo administrador |

### Botones especiales (panel frontal)

| Botón | Menú principal | Modo PIN | Modo biometría | Modo pánico |
|---|---|---|---|---|
| `FACIAL` (`F`) | Sin efecto | Sin efecto | Paso 2 de biometría (pulsación larga 2 s) | Sin efecto |
| `HUELLA` (`Q`) | Sin efecto | Sin efecto | Paso 1 de biometría (pulsación larga 2 s) | Sin efecto |
| `ENTER` (`S`) | Sin efecto | Validar PIN | Sin efecto | Validar PIN admin para desactivar |
| `BORRAR` (`B`) | Pulsación larga (>= 2 s) -> activa pánico | Pulsación corta -> volver al menú. Larga -> pánico | Pulsación corta -> volver al menú. Larga -> pánico | Pulsación corta -> sin efecto (se desactiva con PIN) |

---

## Combinaciones de botones

| Combinación | Duración necesaria | Acción | Condiciones |
|---|---|---|---|
| `BORRAR` + `ENTER` | Mantener 3 segundos | Activar modo administrador | Solo en estado `MENU` (puerta cerrada, sin autenticación en curso) |
| `BORRAR` (solo) | Mantener 2 segundos | Activar alarma de pánico manual | En cualquier estado (excepto bloqueo o pánico ya activo) |

---

## Acciones por pulsación larga

| Botón | Tiempo de pulsación | Acción | Retroalimentación |
|---|---|---|---|
| `HUELLA` (`Q`) | 2 segundos continuos | Validación biométrica exitosa (paso 1) | Barra de progreso en LCD, tonos progresivos, display 7 segmentos muestra segundos |
| `FACIAL` (`F`) | 2 segundos continuos | Validación biométrica exitosa (paso 2) | Igual que arriba |
| `BORRAR` (`B`) | 2 segundos continuos | Activar alarma de pánico | LCD muestra "¡ALARMA ACTIVADA!", LED rojo fijo, buzzer intermitente |
| `BORRAR` + `ENTER` | 3 segundos continuos | Entrar en modo administrador | Segundo display muestra letra `A`, LCD pide PIN actual |

---

## Sensor ultrasónico (HC-SR04) - Acciones automáticas

| Rango de distancia | Acción | Condiciones | Confirmación |
|---|---|---|---|
| < 100 cm | Alarma preventiva de proximidad | Estado `MENU` y puerta cerrada | LED rojo parpadeante, buzzer pitidos cortos |
| 200 - 250 cm | Apertura automática de puerta (salida desde interior) | Puerta cerrada, sin autenticación en curso | Requiere 3 lecturas consecutivas en ese rango |
| 300 - 350 cm | Cierre automático de puerta | Puerta abierta | Requiere 3 lecturas consecutivas en ese rango |

---

## Secuencias de autenticación

### Opción 1: Acceso por PIN

1. En menú principal, presionar tecla `1`.
2. Ingresar 4 dígitos del PIN (mostrados como `*` en LCD).
3. Presionar `ENTER` (`S`).
4. Resultado:
   - **Correcto** -> acceso concedido, puerta se abre.
   - **Incorrecto** -> intentos restantes disminuyen (máx. 3). Al tercer fallo, bloqueo de 60 segundos.

> El display de 7 segmentos muestra en todo momento los intentos restantes (`3` -> `2` -> `1` -> bloqueo).

### Opción 2: Acceso por biometría simulada

1. En menú principal, presionar tecla `2`.
2. **Paso 1 - Huella:** Mantener presionado `HUELLA` (`Q`) durante 2 segundos completos.
   - Si se suelta antes -> se cancela y resta un intento biométrico.
3. **Paso 2 - Facial:** Mantener presionado `FACIAL` (`F`) durante 2 segundos completos.
4. Resultado:
   - **Ambos pasos completados** -> acceso concedido, puerta se abre.
   - **Cancelación en cualquier paso** -> resta un intento biométrico (máx. 3). Al tercer fallo, bloqueo de 60 segundos.

> En cualquier momento durante PIN o biometría, una pulsación corta de `BORRAR` (`B`) cancela y regresa al menú sin consumir un intento.

---

## Estados de alarma y bloqueo

| Estado | Disparador | Duración | Comportamiento | Cómo salir |
|---|---|---|---|---|
| **Bloqueo de PIN** | 3 PINs incorrectos consecutivos | 60 segundos | LED rojo parpadeante, buzzer intermitente (cada 500 ms), LCD muestra cuenta regresiva, ambos displays 7 segmentos muestran decenas y unidades del tiempo restante | Automático al cumplirse los 60 s |
| **Bloqueo biométrico** | 3 cancelaciones biométricas consecutivas | 60 segundos | Igual que bloqueo de PIN | Automático al cumplirse los 60 s |
| **Alarma de pánico** | `BORRAR` sostenido >= 2 s | Indefinida | LED rojo fijo, buzzer rápido (cada 300 ms), LCD muestra "¡ALARMA ACTIVADA!" y pide PIN | Ingresar PIN correcto + `ENTER` (`S`) |
| **Alarma de proximidad** | HC-SR04 detecta objeto < 100 cm | Mientras persista | LED rojo parpadeante, buzzer corto, LCD muestra "¡ALERTA!" | Alejarse del sensor (> 100 cm) |
| **Recordatorio puerta abierta** | Puerta abierta > 15 segundos | Mientras persista | Buzzer intermitente cada 500 ms, segundo display 7 segmentos muestra `0` fijo | Cerrar la puerta (sensor 300-350 cm) |

---

## Modo administrador - Cambio de PIN

| Paso | Acción requerida | Descripción |
|---|---|---|
| 1 - Activar modo | `BORRAR` + `ENTER` sostenido 3 s | Solo funciona en el menú principal con la puerta cerrada. El segundo display muestra `A`. |
| 2 - Verificar PIN actual | Ingresar PIN actual + `ENTER` | Si el PIN es incorrecto, se cancela el modo. |
| 3 - Nuevo PIN | Ingresar nuevo PIN (4 dígitos) + `ENTER` | Los dígitos se muestran como `*` en LCD. |
| 4 - Confirmar PIN | Repetir el nuevo PIN + `ENTER` | Si no coincide, vuelve al paso 3. |
| 5 - Guardado | Automático | El nuevo PIN se escribe en la EEPROM y queda activo inmediatamente. |

> Para cancelar en cualquier paso: presionar `BORRAR` (`B`).

---

## Displays de 7 segmentos - Resumen de uso

| Situación | Display 1 (pines 31-43) | Display 2 (pines 30-42) |
|---|---|---|
| Menú principal | `0` (apagado) | Apagado |
| Ingreso de PIN | Intentos restantes (`3`, `2`, `1`) | Apagado |
| Biometría (hold) | Segundos transcurridos (`0` -> `1` -> `2`) | Apagado |
| Puerta abierta (<= 15 s) | Apagado | Cuenta regresiva del recordatorio (`9`...`0`) |
| Bloqueo general (60 s) | Unidades del tiempo restante | Decenas del tiempo restante |
| Modo administrador | Apagado | Letra `A` |

---

## Pines de conexión (Arduino Mega 2560)

| Componente | Pin(es) |
|---|---|
| LCD I2C (20x4) | SDA = 20, SCL = 21 (dirección `0x3E`) |
| Sensor HC-SR04 | Trig = 26, Echo = 28 |
| Servomotor (puerta) | 13 |
| Buzzer | 2 |
| LED rojo | A0 |
| LED verde | A1 |
| Display 7 seg 1 (a-g) | 31, 33, 35, 37, 39, 41, 43 |
| Display 7 seg 2 (a-g) | 30, 32, 34, 36, 38, 40, 42 |
| Teclado: dígito 7-9 | 3, 4, 5 |
| Teclado: dígito 4-6 | 6, 7, 8 |
| Teclado: dígito 1-3 | 9, 10, 11 |
| Teclado: dígito 0 | 12 |
| Botón FACIAL | A8 |
| Botón ENTER | A9 |
| Botón HUELLA | A10 |
| Botón BORRAR | A11 |
