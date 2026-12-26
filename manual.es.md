# Manual de usuario de Maclock

[English](manual.md) · [Français](manual.fr.md) · **Español** ·
[Deutsch](manual.de.md) · [Italiano](manual.it.md)

Este manual explica cómo utilizar Maclock. Para el montaje y la instalación,
consulta la [guía de construcción](BUILD.md).

## 1. Conoce tu Maclock

Maclock tiene pantalla táctil, control giratorio, dos botones frontales, sensor
táctil superior y palanca de disquete.

| Control | Reloj | Emulador Macintosh |
| --- | --- | --- |
| Control giratorio | Brillo o navegación sin pantalla táctil | Brillo |
| Botón Reloj | Configuración, descartar alarma, despertar pantalla | Intro |
| Botón Alarma | Alarmas y temporizador, posponer, despertar pantalla | Escape |
| Reloj + Alarma | Configuración | Salir de forma segura |
| Pantalla táctil | Menús y puntero | Mover el puntero |
| Sensor superior | Brillo máximo temporal o posponer | Clic del ratón |

Sin pantalla táctil, gira el control para mover la selección parpadeante y
toca el sensor superior para activarla. En el reloj y los salvapantallas sigue
controlando el brillo. La calibración y el emulador no estarán disponibles
hasta reconectar la pantalla y reiniciar Maclock.

![Selección mediante el control giratorio](img/manual/touchless-focus.png)

## 2. Primeros pasos

Conecta Maclock, inserta el disquete cuando aparezcan los símbolos alternos y
espera a que termine el arranque. Se mostrará la esfera elegida.

| Configuración | Reloj Macintosh |
| --- | --- |
| ![Centro de configuración](img/manual/es/configuration-hub.png) | ![Esfera Macintosh](img/manual/clock-macintosh.png) |

Si un aviso vuelve a aparecer tras reiniciar, consulta
[Solución de problemas](TROUBLESHOOTING.md).

## 3. Configuración

Pulsa **Reloj** desde la esfera normal, o mantenlo pulsado al conectar la
alimentación. Las cuatro secciones son:

- **General** — idioma, región, fecha y hora.
- **Pantalla** — esferas, apariencia, salvapantallas y modo nocturno.
- **Sonido** — campanadas, sonidos, volumen y horas de silencio.
- **Sistema** — inicio, Wi-Fi, actualizaciones, herramientas y Acerca de.

Usa **Secciones** para volver al selector y **Salir** para regresar al reloj.
En **Sistema > Inicio**, abre Reloj o Emulador ahora y elige cuál se iniciará la
próxima vez. También puedes conservar el último brillo, usar el mínimo visible
o el máximo.

| Brillo inicial | Modo de inicio |
| --- | --- |
| ![](img/manual/es/preferences.png) | ![](img/manual/es/start-mode.png) |

## 4. Idioma, región, fecha y hora

En **General > Idioma**, elige English, Français, Español, Deutsch o Italiano.
En **General > Regional**, configura el orden de la fecha, 12/24 horas y
Celsius/Fahrenheit.

El idioma elegido se aplica a Maclock, al panel de control web, las esferas
integradas, las pantallas de carga, las etiquetas meteorológicas y las entradas
`{tr.*}` de proyectos personalizados. Los nombres de producto no cambian.

| Idioma | Opciones regionales |
| --- | --- |
| ![](img/manual/es/language.png) | ![](img/manual/es/regional.png) |

Para cambiar la fecha u hora, abre **General > Fecha / Hora**, selecciona una
parte y usa **-** o **+**. Mantén pulsado para repetir.

![Editor de fecha y hora](img/manual/es/date-time.png)

## 5. Esferas y pantalla

En **Pantalla > Esfera**, elige una esfera integrada o personalizada.
Pulsa **Siguiente** para abrir **Ajustes de esfera**. Puedes cambiar la
velocidad de animación, el parpadeo de los dos puntos, el movimiento continuo
del segundero y la visualización de los segundos. El resultado depende de la
esfera. En las esferas personalizadas, **Mostrar segundos** también controla
las capas que dependen de esta opción.

| Esfera | Ajustes de esfera |
| --- | --- |
| ![Esfera](img/manual/es/clock-face.png) | ![Ajustes de esfera](img/manual/es/face-style.png) |

| Macintosh | Compacta | Analógica |
| --- | --- | --- |
| ![](img/manual/clock-macintosh.png) | ![](img/manual/clock-compact.png) | ![](img/manual/clock-analog.png) |

| Flip | Odómetro | Mac OS 8 |
| --- | --- | --- |
| ![](img/manual/clock-flip.png) | ![](img/manual/clock-odometer.png) | ![](img/manual/clock-macos8.png) |

Las esferas pueden mostrar texto traducido y capas solo cuando hay una alarma
activa. La vista previa del editor no cambia la esfera seleccionada en el reloj.

## 6. Salvapantallas

Abre **Pantalla > Salvapantallas**. **Reproducir** muestra una vista previa sin
cambiar la opción guardada; **Aleatorio** alterna los modos y **Desactivado**
impide el inicio automático.

![Ajustes del salvapantallas](img/manual/es/screensaver.png)

| After Dark | Campo de estrellas | Mac rebotando |
| --- | --- | --- |
| ![](img/manual/screensaver-after-dark.png) | ![](img/manual/screensaver-starfield.png) | ![](img/manual/screensaver-bouncing-mac.png) |

| Lluvia Matrix | Tuberías | Relojes voladores |
| --- | --- | --- |
| ![](img/manual/screensaver-matrix-rain.png) | ![](img/manual/screensaver-pipes.png) | ![](img/manual/screensaver-flying-clocks.png) |

| Tostadoras voladoras | Marquesina | Reloj de lluvia digital |
| --- | --- | --- |
| ![](img/manual/screensaver-flying-toasters.png) | ![](img/manual/screensaver-marquee.png) | ![](img/manual/screensaver-digital-rain-clock.png) |

| Mystify | Acuario | Juego de la vida |
| --- | --- | --- |
| ![](img/manual/screensaver-mystify.png) | ![](img/manual/screensaver-aquarium.png) | ![](img/manual/screensaver-life.png) |

| Laberinto | Desfile de errores | Ventana lluviosa |
| --- | --- | --- |
| ![](img/manual/screensaver-maze.png) | ![](img/manual/screensaver-error-parade.png) | ![](img/manual/screensaver-rainy-window.png) |

| Fuegos artificiales | Presentación de fotos |
| --- | --- |
| ![](img/manual/screensaver-fireworks.png) | ![](img/manual/screensaver-photo-slideshow.png) |

La aplicación Salvapantallas del panel web permite añadir, ver y borrar las
fotos de la presentación.

## 7. Modo nocturno

En **Pantalla > Noche**, activa el horario, elige inicio y fin y decide entre
atenuar o apagar la pantalla. El reloj y las alarmas siguen activos. Toca la
pantalla o el sensor, o pulsa un botón frontal, para despertarla temporalmente.

| Horario | Comportamiento |
| --- | --- |
| ![](img/manual/es/night-schedule.png) | ![](img/manual/es/night-behavior.png) |

## 8. Alarmas

Pulsa **Alarma**, elige **Alarma** y una de las ocho alarmas. Ajusta hora,
repetición semanal o única, etiqueta, sonido y volumen. El volumen gradual y
la pantalla de amanecer son opcionales. Pulsa **Guardar**.

| Inicio | Selección | Hora |
| --- | --- | --- |
| ![](img/manual/alarm-timer-home.png) | ![](img/manual/alarm-selection.png) | ![](img/manual/alarm-time.png) |

| Días | Sonido | Volumen |
| --- | --- | --- |
| ![](img/manual/alarm-days.png) | ![](img/manual/alarm-sound.png) | ![](img/manual/alarm-volume.png) |

Una alarma única se desactiva después de sonar. Para posponer nueve minutos,
pulsa Alarma, toca el sensor superior o elige **Posponer**. Para detenerla,
pulsa Reloj o elige **Descartar**.

## 9. Temporizador

En **Alarma > Temporizador**, elige uno de los tres temporizadores independientes.
Ajusta con **-10**, **-1**, **+1** y **+10**. Usa **Etiqueta** para elegir un
nombre o escríbelo en el panel web. Pulsa **Iniciar**. **Detener** solo afecta
al temporizador seleccionado. La esfera muestra el menor tiempo restante.
Los avisos suenan uno a uno después de las alarmas. Al reiniciar solo se
conservan los ajustes.

![Editor del temporizador](img/manual/timer-editor.png)

## 10. Campanada horaria

En **Sonido**, selecciona ninguna campanada, cada hora o cada cuarto de hora,
además del sonido, volumen y horas de silencio.

| Frecuencia | Sonido | Volumen | Silencio |
| --- | --- | --- | --- |
| ![](img/manual/es/chime-mode.png) | ![](img/manual/es/chime-sound.png) | ![](img/manual/es/chime-volume.png) | ![](img/manual/es/quiet-hours.png) |

## 11. Wi-Fi y tiempo

El Wi-Fi es opcional. Abre **Sistema > Wi-Fi > Configurar Wi-Fi**, escanea el
QR, selecciona tu red, introduce la contraseña y después ciudad y país. Maclock
podrá sincronizar la hora, mostrar el tiempo, buscar actualizaciones y ofrecer
el panel web.

| Wi-Fi | QR de configuración |
| --- | --- |
| ![](img/manual/es/wifi.png) | ![](img/manual/wifi-setup-qr.png) |

## 12. Panel de control web

Para gestionar copias, archivos de Mini vMac, credenciales MQTT y actualizaciones, elige **Sistema → Wi-Fi → Web: 5 min** en el reloj. El permiso se aplica a todos los equipos de la red local. Pulsa **Bloquear** para revocarlo. Debes aportar los archivos del emulador.

Desde la misma red, abre la dirección de **Sistema > Herramientas >
Diagnóstico**. En ordenador, un clic selecciona y dos abren; en pantalla táctil,
un toque abre. Cierra la ventana o pulsa fuera para volver al lanzador.

![Lanzador del panel web](img/manual/control-panel-launcher.png)

El panel controla apariencia, ubicación, salvapantallas, temporizadores,
alarmas, noche, campanadas, sonidos, actualizaciones, copias de seguridad y
archivos del emulador. Si cierras cambios no guardados, puedes seguir editando
o descartarlos.

### Editores de esferas y pantallas de carga

Las aplicaciones **Editor de esferas** y **Editor de pantalla de carga** sirven
para crear y guardar un proyecto, renombrarlo, duplicarlo, protegerlo o
eliminarlo. Importa o exporta una esfera como JSON; para una pantalla de carga,
usa JSON o un archivo ZIP para incluir sus imágenes PNG. Las PNG de cada
proyecto se suben desde su editor.

La vista previa del Editor de esferas muestra el resultado sin cambiar la esfera
activa. El editor de pantalla de carga puede previsualizar los módulos I2C
detectados y la pantalla de carga seleccionada. En **Apariencia**, selecciona
la pantalla de carga, su sonido y su volumen.

**Gestor de sonidos** permite soltar o elegir un MP3, importar una URL, buscar
en MyInstants, previsualizar y borrar sonidos añadidos. Los sonidos integrados
no se pueden borrar.

![Gestor de sonidos](img/manual/sound-manager-web.png)

**Copia de configuración**

| Incluido en el ZIP | Al seleccionar la categoría |
|---|---|
| Ajustes y alarmas + MQTT | Aplica preferencias y calibración táctil |
| Sonidos | Sustituye sonidos descargados del mismo nombre |
| Esferas | Restaura esferas e imágenes |
| Pantallas de carga | Restaura pantallas de carga e imágenes |
| Fotos | Sustituye fotos del mismo nombre |
| Disquetes | Sustituye los disquetes 1–9 incluidos |
| ROM | Sustituye vMac.ROM si está incluida |

Se excluyen las contraseñas. Mantén el ZIP en privado: los disquetes y la ROM pueden contener datos personales o bajo licencia. Solo se sustituyen los archivos con la misma ruta.

Elige el ZIP y desmarca las categorías que quieras conservar sin cambios. Al
principio se seleccionan las siete. Revisa los archivos nuevos, los reemplazos y el
espacio libre antes de confirmar. Los ajustes incluyen alarmas, calibración táctil
y preferencias MQTT sin contraseñas. Si hay un conflicto con el servidor MQTT,
excluye los ajustes o borra la contraseña MQTT solo si puedes volver a introducirla.

**MQTT** ofrece una integración
opcional con sistemas domóticos compatibles.

## 13. Actualizaciones

Abre **Sistema > Actualización de software** o la aplicación web equivalente.

| Página de actualización | Nueva versión |
| --- | --- |
| ![](img/manual/es/software-update-page.png) | ![](img/manual/software-update.png) |

Elige **Actualizar**, **Más tarde** o **Ignorar**. Mantén Maclock conectado a
la corriente y al Wi-Fi. Tras una interrupción, reinicia y espera a que termine la recuperación. Si la descarga quedó incompleta, vuelve a iniciarla.
Los sonidos y archivos del emulador se conservan; si falta espacio, elimina
sonidos que no necesites.

## 14. Herramientas y Acerca de

**Sistema > Herramientas** contiene diagnóstico y mantenimiento. Diagnóstico
muestra el estado de las funciones principales. **Acerca de** muestra el autor
y un QR del proyecto.

| Herramientas | Diagnóstico | Acerca de |
| --- | --- | --- |
| ![](img/manual/es/tools.png) | ![](img/manual/diagnostics.png) | ![](img/manual/es/about.png) |

## 15. Emulador Macintosh

Solo está disponible con pantalla táctil. Arrastra para mover el puntero, toca
el sensor superior para hacer clic, usa Reloj como Intro y Alarma como Escape.
La rueda ajusta el brillo. Mantén **Reloj + Alarma** dos segundos para salir de
forma segura antes de desconectar la alimentación.

| Acerca de este Macintosh | MacPaint |
| --- | --- |
| ![](img/emulator_about.jpg) | ![](img/emulator_paint.jpg) |

**Archivos Mini vMac** en el panel web permite copiar, sustituir o añadir
archivos. Haz copias de lo importante y usa solo software que puedas utilizar
legalmente.

## 16. Calibración táctil

Si los toques no coinciden con los controles, abre Configuración y pulsa Reloj
otra vez. Toca y suelta las cuatro cruces en orden. Reloj cancela el proceso
sin guardar.

![Cruz de calibración](img/manual/touch-calibration.png)

## 17. Mantenimiento y recuperación

Después de cargar LittleFS se actualizan las esferas y pantallas de carga
integradas; guarda antes tus proyectos y medios modificados. Si la lista de un
editor aparece vacía en el simulador, restablece su estado y reinícialo: los
proyectos integrados se crearán de nuevo.

Si falta o no es válido el proyecto de pantalla de carga seleccionado, Maclock
elige el primer proyecto válido disponible y, como último recurso, usa la
pantalla de arranque clásica. Revisa el JSON del proyecto, sus PNG, el sonido y
los nombres de módulos I2C, y vuelve a cargar LittleFS si hace falta.
