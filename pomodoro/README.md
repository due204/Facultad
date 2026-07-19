# 🍅 Pomodoro

Una aplicación **minimalista**, **ligera** y **multiplataforma** escrita en **C#** utilizando **GtkSharp**, diseñada para ayudar a estudiar utilizando la técnica **Pomodoro**.

La aplicación permanece en la bandeja del sistema y permite controlar los ciclos de estudio y descanso con un único clic.

---

## Características

- 🍅 Icono en la bandeja del sistema.
- 🔴 Icono rojo durante el tiempo de estudio.
- 🟢 Icono verde durante el tiempo de descanso.
- ⏱ Temporizador configurable.
- 🎵 Alarma configurable mediante un archivo de audio.
- ⚙️ Configuración mediante un archivo de texto.
- 🖱 Control completo con el mouse.
- 📦 Muy bajo consumo de recursos.
- 🐧 Desarrollado principalmente para GNU/Linux.
- 💻 Código completamente escrito en C#.

---

# Funcionamiento

El funcionamiento es muy sencillo.

1. Se inicia la aplicación.
2. Aparece un tomate rojo en la bandeja del sistema.
3. Un clic inicia el período de estudio.
4. Al finalizar, suena una alarma y el icono cambia a verde.
5. Un nuevo clic detiene la alarma e inicia el descanso.
6. Al finalizar el descanso vuelve a sonar la alarma.
7. Un clic vuelve a comenzar un nuevo ciclo.

Todo el programa puede manejarse únicamente desde el icono de la bandeja.

---

# Menú contextual

Al hacer clic derecho sobre el icono se muestra un menú con la opción:

- Salir

---

# Archivo de configuración

La aplicación utiliza un archivo llamado:

```text
pomodoro.conf
```

Ejemplo:

```ini
# Iconos
icono_trabajo=tomate-rojo.png
icono_descanso=tomate-verde.png

# Tiempos (minutos)
tiempo_trabajo=25
tiempo_descanso=5

# Console.Beep (solo Windows)
frecuencia=1000
duracion=500

# Archivo de audio
alarma=alarma.mp3
```

---

# Dependencias

## Desarrollo

- .NET 8
- GtkSharp 3

---

## Ejecución en Debian

Instalar:

```bash
sudo apt install dotnet-runtime-8.0
sudo apt install libgtk-3-0
sudo apt install mplayer
```

---

# Compilar

```bash
dotnet build
```

---

# Ejecutar

```bash
./pomodoro
```

o

```bash
dotnet pomodoro.dll
```

---

# Distribución

Para distribuir la aplicación basta con copiar los siguientes archivos:

```text
pomodoro
pomodoro.dll
pomodoro.deps.json
pomodoro.runtimeconfig.json

AtkSharp.dll
CairoSharp.dll
GdkSharp.dll
GioSharp.dll
GLibSharp.dll
GtkSharp.dll
PangoSharp.dll

pomodoro.conf

tomate-rojo.png
tomate-verde.png

alarma.mp3
```

---

# Tecnologías utilizadas

- C#
- .NET 8
- GtkSharp
- GTK3

---

# Filosofía del proyecto

Este proyecto intenta seguir la filosofía clásica de las herramientas de Unix:

> **Hacer una sola cosa y hacerla bien.**

No pretende ser una suite de productividad, sino un temporizador Pomodoro sencillo, rápido y con el menor consumo posible de recursos.

---

# Estado del proyecto

Actualmente el proyecto se encuentra en desarrollo.

Las funcionalidades básicas ya se encuentran implementadas y el objetivo es continuar mejorando la portabilidad y agregar nuevas características manteniendo siempre la simplicidad del programa.

---

# Licencia

Este proyecto se distribuye bajo la licencia MIT.

