# BalinorPro

Driver [INDI](https://indilib.org/) para "BalinorPro", una caja auxiliar de
observatorio que combina sensores ambientales (temperatura, humedad, punto de
rocío), monitorización de consumo (voltaje/corriente) y control de hasta 5
salidas de potencia de 12V más 2 salidas PWM (para resistencias anti-rocío o
brillo de panel de flats).

El driver expone tres roles INDI simultáneamente sobre el mismo dispositivo:

- `INDI::DefaultDevice` — ciclo de vida estándar del driver.
- `INDI::WeatherInterface` — temperatura, humedad, punto de rocío.
- `INDI::PowerInterface` (interfaz propia de este proyecto, en
  [include/indipowerinterface.h](include/indipowerinterface.h) /
  [src/indipowerinterface.cpp](src/indipowerinterface.cpp)) — voltaje,
  corriente y parámetros críticos de alimentación.

## Compilación

Dependencias:

- CMake >= 3.13
- Compilador C++17
- `libindi-dev` (INDI Library headers/CMake config)

```bash
mkdir -p build
cd build
cmake ..
make
sudo make install
```

El `CMakeLists.txt` ya fija `/usr` como prefix de instalación por defecto en
Linux (salvo que pases tu propio `-DCMAKE_INSTALL_PREFIX`), que es la ruta
que KStars/EKOS escanean (`/usr/share/indi`, donde vive `drivers.xml` junto
con el resto de drivers oficiales). Con eso, `sudo make install` coloca:

- el binario en `/usr/bin/balinorpro`
- el descriptor en `/usr/share/indi/indi_balinorpro.xml` (generado desde
  [indi_balinorpro.xml.cmake](indi_balinorpro.xml.cmake) con la versión
  definida en `CMakeLists.txt`)

**Importante:** el fichero XML tiene que llamarse `indi_*.xml` (o
`drivers.xml`) sí o sí — el escáner de drivers de KStars
(`DriverManager::readXMLDrivers()`) filtra la carpeta con
`QDir::setNameFilters({"indi_*.xml", "drivers.xml"})` antes de mirar el
contenido, así que un XML con otro nombre (p. ej. `balinorpro.xml`) nunca
llega a listarse, sin importar lo que diga el `<device label>` de dentro.
El binario y la clase sí pueden llamarse como quieras; solo el nombre del
fichero XML está atado a esa convención.

Tras instalar, reinicia KStars (o al menos el gestor de perfiles de EKOS)
para que relea `/usr/share/indi` y aparezca "BalinorPro" bajo Auxiliary.

## Conexión

Dispositivo serie, 9600 baudios, 8N1. El usuario que ejecute `indiserver`
necesita permisos sobre el puerto serie (normalmente pertenecer al grupo
`dialout` en Debian/Ubuntu).

## Protocolo serie

Todos los comandos y respuestas terminan en `#` (`0x23`). Comandos usados por
el driver (ver constantes en
[include/balinorpro.h](include/balinorpro.h)):

| Comando | Descripción                              |
|---------|-------------------------------------------|
| `#`     | Handshake / ping                           |
| `V#`    | Leer voltaje (valor/100 = V)               |
| `A#`    | Leer corriente (valor/100 = A)             |
| `T#`    | Leer temperatura (valor/100 = °C)          |
| `H#`    | Leer humedad (valor/100 = %)               |
| `D#`    | Leer punto de rocío (valor/100 = °C)       |
| `S1#`.. `S5#` | Leer estado de salidas de potencia 1-5 |
| `S6#`   | Leer modo PWM 1 (0=OFF, 1=ON, 2=AUTO)      |
| `S7#`   | Leer modo PWM 2                            |
| `P#`, `U#`, `X#`, `Y#`, `Z#` | Conmutar salida de potencia 1-5 |
| `O<n>#` | Fijar modo PWM 1 (`n`: 0/1/2)              |
| `J<n>#` | Fijar modo PWM 2 (`n`: 0/1/2)              |
| `PE:xxxxx` | Fijar qué salidas quedan encendidas al arrancar |
| `PF#`   | Reiniciar el dispositivo                   |
| `PV`    | Consultar versión de firmware               |

## Problemas conocidos

- **Handshake y primeras lecturas poco fiables tras conectar**: en pruebas de
  campo, la primera respuesta del dispositivo tras conectar suele venir
  vacía o corrupta, y la segunda o tercera lectura ya es correcta.
  `Handshake()` ya reintenta hasta 3 veces por este motivo
  ([src/balinorpro.cpp](src/balinorpro.cpp) función `Handshake`).
  **Ojo**: el resto de comandos que pasan por `sendCommand()`/`sendcmd()` NO
  reintentan realmente pese a tener un bucle `for` que lo sugiere (solo
  itera una vez) — si el mismo problema aparece en lecturas de sensores o
  conmutación de salidas fuera del handshake inicial, es candidato a
  revisar en una futura iteración del driver.
- El driver tiene deuda de diseño documentada por separado (duplicación
  entre `PowerInterface`/`WeatherInterface`, propiedades V1/V2 conviviendo,
  etc.) pendiente de una refactorización progresiva.

## Estado del proyecto

Versión actual: 1.2 (`setVersion(1, 2)` en el constructor de `BalinorPro`).
