# 🧮 iprimos - Calculadora de π(x) sin Criba

![HTML5](https://img.shields.io/badge/HTML5-E34F26?style=for-the-badge&logo=html5&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-F7DF1E?style=for-the-badge&logo=javascript&logoColor=black)
![C](https://img.shields.io/badge/C-00599C?style=for-the-badge&logo=c&logoColor=white)
![SDL2](https://img.shields.io/badge/SDL2-1B7A8C?style=for-the-badge&logo=SDL&logoColor=white)
![CSS3](https://img.shields.io/badge/CSS3-1572B6?style=for-the-badge&logo=css3&logoColor=white)
![License: Public Domain](https://img.shields.io/badge/License-Public_Domain-brightgreen.svg?style=for-the-badge)

Una herramienta de código abierto que calcula la función contadora de números primos **π(x)** de forma exacta y aproximada **sin utilizar la Criba de Eratóstenes** ni iterar sobre los números primos.

El proyecto incluye dos implementaciones independientes con la misma interfaz lógica:
1. **Versión Web:** Un solo archivo `index.html` con Vanilla JavaScript, CSS nativo y cálculo asíncrono.
2. **Versión Nativa (C + SDL2):** Ubicada en la carpeta `iprimos_c`, utilizando C, SDL2 para la interfaz gráfica y MPFR para precisión arbitraria.

Ambas versiones implementan tres enfoques matemáticos y computacionales avanzados, con soporte de alta precisión, cálculo asíncrono (para evitar bloqueos), una barra de progreso detallada, y un editor de texto con menú contextual (cortar, copiar, pegar, seleccionar).

---

## 🚀 Características

*   **Tres métodos de cálculo:** Explícito (Riemann), Combinatorio (Lucy_Hedgehog) y Fusión.
*   **Alta precisión y soporte de 47 dígitos:** La Fórmula Explícita utiliza `decimal.js` (Web) o `MPFR` (C) para garantizar hasta 50 cifras de precisión, mostrando los resultados con 4 decimales. La entrada de texto soporta hasta 47 dígitos en la versión de C.
*   **Selector de RAM (Versión C):** Un menú desplegable permite seleccionar el límite de memoria RAM (desde 2 GB hasta 512 GB) para calcular con seguridad cuánto puede escalar el algoritmo Combinatorio antes de abortar por falta de memoria.
*   **Diseño en 4 filas:** Interfaz optimizada para facilitar la lectura, con el número original en la primera fila y los tres métodos a continuación.
*   **Actualización en vivo:** El número original se formatea y actualiza automáticamente mientras se escribe.
*   **Agrupación personalizable:** Un *checkbox* permite agrupar visualmente los números en bloques de 3 dígitos (miles) o de 6 dígitos (millones/millares de millones).
*   **Cálculo asíncrono:** El algoritmo combinatorio cede el control, permitiendo ver el progreso en tiempo real y **cancelar** la operación en cualquier momento.
*   **Estadísticas detalladas:** Muestra porcentaje de progreso, iteración actual, tiempo transcurrido, tiempo restante (mínimo y máximo) y fechas exactas de inicio y fin estimado (formato `DD/MM/YYYY HH:MM:SS`). Los tiempos están alineados con espacios para una lectura uniforme.
*   **Entrada de texto avanzada:** Soporte para menú contextual (Clic derecho: Cortar, Copiar, Pegar, Seleccionar todo) y atajos de teclado (`Ctrl+C`, `Ctrl+V`, `Ctrl+X`, `Ctrl+A`, `Shift + Flechas`, `Home`, `End`).
*   **Persistencia:** El valor de `x`, el estado de los *checkboxes* y la preferencia de agrupación se guardan en el `localStorage` (Web) o en un archivo de configuración local (C).

### Los Métodos

#### 1. Fórmula Explícita de Riemann (Analítico)
Utiliza la **Función R(x)** de Riemann, calculada mediante la Serie de Gram, y le suma las correcciones de los primeros 10 **ceros no triviales de la función Zeta de Riemann**.
*   **Precisión:** Altísima aproximación asintótica (error < 0.04%).
*   **Nota técnica:** Soporta números de entrada de hasta 47 dígitos sin perder precisión, aunque el resultado final sea un decimal aproximado, no un entero exacto.

#### 2. Algoritmo Combinatorio (Exacto)
Implementa el algoritmo **Lucy_Hedgehog** (una variante optimizada del algoritmo de Meissel-Lehmer). En lugar de buscar primos, cuenta las actualizaciones en un mapa dinámico de divisores. Al ser asíncrono, reporta su progreso basándose en el divisor `p` actual frente al límite `r`.
*   **Precisión:** **Exacta**.
*   **Complejidad:** O(x<sup>3/4</sup>).
*   **Límite:** Debido al uso de memoria RAM para almacenar los mapas, está limitado a lo que permita tu equipo y por el tipo de dato `uint64_t` (hasta x ≈ 18.4 trillones). En caso de exceder la RAM seleccionada o el límite de 64 bits, el programa mostrará "Límite excedido" y solo calculará la Fórmula Explícita.

#### 3. Método de Fusión (Híbrido)
Combina la velocidad de la Fórmula Explícita con la certeza del Método Combinatorio. Usa Riemann para estimar el valor y el Combinatorio para validar y obtener el entero exacto.

---

## 🛠️ Cómo usarlo

### Versión Web

No necesitas instalar nada. Es un archivo HTML estático.

1. Clona este repositorio:
    ```bash
    git clone https://github.com/xelirse/iprimos_html.git
    ```
2. Abre el archivo `index.html` en cualquier navegador moderno.
3. Introduce un número (por ejemplo, `20931457`), selecciona los métodos deseados y presiona **Calcular**.

### Versión C + SDL2

La versión nativa se encuentra en la carpeta `iprimos_c` y contiene los siguientes archivos:
*   `main.c`: Código fuente completo en C.
*   `Makefile`: Script de compilación para sistemas Unix/Linux.
*   `compilar_iprimos_c.sh`: Script de compilación automática (detecta dependencias en macOS, Linux o Windows MSYS2).

**Dependencias necesarias:**
*   Compilador de C (GCC/Clang)
*   SDL2 y SDL2_ttf
*   MPFR (GNU MPFR para precisión de punto flotante)
*   pkg-config

**Compilación manual (Linux/Ubuntu):**
```bash
sudo apt update
sudo apt install build-essential libsdl2-dev libsdl2-ttf-dev libmpfr-dev pkg-config
cd iprimos_c
make
./iprimos
```

**Compilación en macOS (Homebrew):**
```bash
brew install sdl2 sdl2_ttf mpfr pkg-config
cd iprimos_c
make
./iprimos
```

**Compilación en Windows (MSYS2):**
```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_ttf mingw-w64-x86_64-mpfr pkgconf
cd iprimos_c
make
./iprimos.exe
```

---

## 🧠 Detalles Matemáticos

### La Fórmula Explícita
La fórmula utilizada para aproximar π(x) es:

```text
π(x) ≈ R(x) - Σ R(x^ρ)
```

Donde:
*   **R(x)** es el término principal calculado con la serie de Gram.
*   **ρ** son los ceros no triviales de la función Zeta (1/2 + iγ). En el código, se usan los primeros 10 valores de γ.

### El Algoritmo Combinatorio
El método `primeCountCombinatorialAsync(n)` (Web) y `comb_worker` (C) utilizan una estructura de datos basada en el algoritmo de *Lucy_Hedgehog*, que calcula iterativamente los valores de la función de conteo de primos para los cocientes ⌊n/i⌋, logrando el valor exacto sin almacenar un solo número primo.

---

## 📈 Rendimiento y Limitaciones

| Método | Exactitud | Velocidad | Límite Práctico |
| :--- | :--- | :--- | :--- |
| **Explícito** | Aproximada (50 cifras) | Inmediata | 47 dígitos en C (depende de la memoria de MPFR) |
| **Combinatorio** | **100% Exacta** | Rápida | Limitado por la RAM seleccionada y el límite de `uint64_t` (~1.8×10<sup>19</sup>) |
| **Fusión** | **100% Exacta** | Rápida | Usa Combinatorio + validación |

> **⚠️ Advertencia:** Si intentas calcular un número mayor a lo que permite el tipo de dato `uint64_t` (aprox. 1.8×10<sup>19</sup>) o mayor a la RAM que hayas seleccionado, el método combinatorio fallará de forma segura. La aplicación mostrará un aviso ("Límite excedido") y solo calculará la Fórmula Explícita.

---

## 💻 Tecnologías utilizadas

**Versión Web:**
*   **HTML5** (Semántico)
*   **Vanilla JavaScript** (Sin frameworks, matemáticas puras y asincronía)
*   **CSS3 Nativo** (Variables CSS, Flexbox, Grid)
*   **Decimal.js** (Librería externa vía CDN exclusivamente para precisión de 50 cifras)
*   **Web Storage API** (`localStorage` para preferencias y estado)
*   **Performance API** (`performance.now()` para el control preciso del tiempo)

**Versión C:**
*   **C (C99 o superior)**
*   **SDL2 / SDL2_ttf** (Interfaz gráfica, renderizado de texto y gestión de ventanas)
*   **MPFR** (Precisión arbitraria para la Fórmula Explícita)
*   **Pthreads / SDL_Thread** (Cálculo asíncrono en un hilo separado para evitar bloqueos)

---

## 🤝 Contribuciones

Las contribuciones son bienvenidas. Si deseas optimizar el uso de memoria del método combinatorio, o si deseas añadir más ceros de Zeta precalculados, ¡siéntete libre de hacer un Pull Request!

## 📄 Licencia

Este proyecto está liberado al **Dominio Público** (Public Domain) bajo la licencia **Unlicense** / **CC0**. 

No hay restricciones de copyright. Puedes copiar, modificar, distribuir y usar este código para cualquier propósito, comercial o no comercial, sin pedir permiso ni dar crédito.
