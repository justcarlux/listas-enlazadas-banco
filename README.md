# 🏦 listas-enlazadas-banco

Simulación interactiva desarrollada en C++, [raylib](https://www.raylib.com/) y [raygui](https://github.com/raysan5/raygui) que modela la atención de clientes en las cajas de un banco, donde la fila de cada caja se representa como una **lista doblemente enlazada**, llevando el control de los depósitos y retiros de cada caja y del dinero en la bóveda. Desarrollado para la materia de **Taller de Estructuras de Datos** en la **Universidad de Oriente**.

# Compilación y Ejecución

Este proyecto está construido a partir de la plantilla multiplataforma **raylib-quickstart**. Las instrucciones completas de configuración, compilación y ejecución para Windows, Linux y macOS se encuentran detalladas en el repositorio original de la plantilla:

- [raylib-extras/raylib-quickstart: A simple cross platform template for windows, linux, and MacOS](https://github.com/raylib-extras/raylib-quickstart)

# Modos de la Aplicación

La aplicación permite parametrizar el número de **cajas** (entre 2 y 8), la cantidad de **clientes iniciales** (entre 1 y 200) y el **total máximo de clientes** de la simulación (entre 1 y 2000, nunca menor que los clientes iniciales). Los clientes se generan de forma pseudoaleatoria en cada simulación.

### 1. Modo Simulación: Botón `Empezar simulación`:

Reproduce la atención de los clientes turno a turno. Cada caja muestra el dinero que tiene, sus depósitos (**D**), retiros (**R**) y retiros rechazados (**X**), y debajo su fila de clientes: en dorado los **preferenciales** y en azul los **normales**, cada uno con su número y el monto a depositar (`+`) o retirar (`-`). Al pasar el cursor sobre una caja se muestra el detalle de su actividad. La velocidad de la simulación se ajusta con los botones `-` y `+` de la barra de estado.

### 2. Botón `Pausar` / `Reanudar`:

Detiene la simulación en el turno actual para revisar el estado de las filas y la continúa cuando se desee.

### 3. Botón `Ir al final`:

Termina la simulación al instante y muestra el **reporte final**: los depósitos, retiros, rechazos y dinero de cada caja, junto con la comprobación de que el dinero se conserva (**bóveda inicial + depósitos - retiros = bóveda + cajas**).

# Reglas

- El 30% de las cajas (redondeado hacia arriba) son **preferenciales**; el resto son **normales**.
- Cada fila admite como máximo **25 personas**; el resto espera afuera en una fila preferencial o normal.
- Cada **3 personas** atendidas en una caja normal, esa caja atiende al primero de la fila preferencial más larga.
- Si una caja preferencial no tiene fila, atiende secuencialmente al primero de las filas normales.
- Por cada **2 personas** que salen de una fila, llegan **8 personas** nuevas al banco.
- La **bóveda** inicia con **$100.000**. Los depósitos entran a la caja y los retiros se pagan con el dinero de la caja; lo que falte sale de la bóveda.
- Si un retiro supera el dinero disponible, se **adelanta** al primer depositante de la fila. Si no hay depositantes, el retiro se **rechaza**.

# Créditos

- **Tipografía**: [Ubuntu - Google Fonts](https://fonts.google.com/specimen/Ubuntu).
