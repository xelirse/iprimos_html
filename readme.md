# 🧮 iprimos - Calculadora de π(x) sin Criba

![HTML5](https://img.shields.io/badge/HTML5-E34F26?style=for-the-badge&logo=html5&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-F7DF1E?style=for-the-badge&logo=javascript&logoColor=black)
![C](https://img.shields.io/badge/C-00599C?style=for-the-badge&logo=c&logoColor=white)
![SDL2](https://img.shields.io/badge/SDL2-1B7A8C?style=for-the-badge&logo=SDL&logoColor=white)
![MPFR](https://img.shields.io/badge/MPFR-2E7D32?style=for-the-badge)
![CSS3](https://img.shields.io/badge/CSS3-1572B6?style=for-the-badge&logo=css3&logoColor=white)
![License: Public Domain](https://img.shields.io/badge/License-Public_Domain-brightgreen.svg?style=for-the-badge)

Una herramienta de código abierto que calcula la función contadora de números primos **π(x)** de forma exacta y aproximada **sin utilizar la Criba de Eratóstenes** ni iterar sobre los números primos.

El proyecto incluye dos implementaciones independientes:

1. **Versión Web:** un solo archivo `index.html` con Vanilla JavaScript, CSS nativo y cálculo asíncrono.
2. **Versión Nativa (C + SDL2):** ubicada en la carpeta `iprimos_c`, con interfaz gráfica SDL2, precisión arbitraria con MPFR, entrada de hasta 47 dígitos, gestor de bloques comprimidos y pestaña de sesiones con guardado y reanudación.

---

## 🚀 Características

### Comunes a ambas versiones

*   **Tres métodos de cálculo:** Explícito (Riemann), Combinatorio (Lucy_Hedgehog) y Fusión.
*   **Alta precisión:** la Fórmula Explícita usa `decimal.js` (Web) o `MPFR` a 256 bits (C), mostrando resultados con 4 decimales.
*   **Diseño en 4 filas:** número original arriba y los tres métodos debajo.
*   **Actualización en vivo:** el número original se formatea mientras se escribe.
*   **Agrupación personalizable:** bloques de 3 dígitos (miles) o de 6 dígitos (millones/millares de millones).
*   **Cálculo asíncrono:** el algoritmo combinatorio cede el control y permite **cancelar** la operación.
*   **Estadísticas detalladas:** porcentaje de progreso, iteración actual, tiempo transcurrido, tiempo restante y fechas exactas de inicio y fin estimado (`DD/MM/YYYY HH:MM:SS`).
*   **Entrada de texto avanzada:** menú contextual (Clic derecho: Cortar, Copiar, Pegar, Seleccionar todo) y atajos de teclado (`Ctrl+C`, `Ctrl+V`, `Ctrl+X`, `Ctrl+A`, `Shift + Flechas`, `Home`, `End`).
*   **Persistencia:** valor de `x`, estado de los *checkboxes* y preferencia de agrupación.

### Exclusivas de la versión C + SDL2

*   **Entrada de hasta 47 dígitos** en el campo `x`.
*   **Selector de RAM:** 2, 4, 8, 16, 32, 64, 128, 256 o 512 GB (8 GB por defecto). Define el límite de RAM comprimida del `BlockStore`.
*   **`BlockStore` comprimido:** los arreglos de Lucy_Hedgehog se almacenan en bloques de 1024 entradas comprimidos con delta + zigzag + varint, con caché caliente de 512 bloques y derrame a archivo temporal cuando se supera el límite de RAM.
*   **Liberación por liveness:** los bloques que ya no se usarán (en `small` o `large`) se destruyen en cuanto `p` los deja atrás.
*   **Pestaña Sesiones:**
    *   Guardado y reanudación del progreso en `sesiones/sesion_<x>.bin`.
    *   Autoguardado configurable: **15 minutos (por defecto)**, 30 min, 1 h, 3 h, 6 h o 12 h.
    *   Botón **Guardar sesión ahora** y botón **Liberar sesión** (libera la RAM de la sesión cargada).
    *   Autoguardado también al cancelar si está activado.
    *   Reanudación exacta desde `p + 1` sin reiniciar Lucy_Hedgehog.
    *   La sesión actual se resalta con fondo bordó en la lista.
*   **Fórmula Explícita con cotas:** muestra `Inf` y `Sup` calculados con la cota de Schoenfeld, la diferencia entre `li(x)` y `R(x)` y el truncamiento de ceros. La serie de Gram adapta el número de términos a `ln(x)`.
*   **Valor en vivo en Combinatorio y Fusión:** mientras el hilo trabaja, ambas filas muestran `Res` (parcial de Lucy_Hedgehog), `Inf` y `Sup`, alineados uno debajo del otro y cubriendo siempre el valor de la Fórmula Explícita.
*   **Tiempos legibles y alineados:** `Transcurrido` y `Restante` muestran solo las unidades iniciales distintas de cero y añaden meses/años cuando hace falta; nunca aparecen valores negativos ni desbordamientos.
*   **Estimación combinada del restante:** promedio de la velocidad global, del último segundo y del último minuto.
*   **`Inicio:` fijo:** se toma una sola vez al pulsar Calcular.
*   **Cancelación inmediata:** se comprueba `g_cancel` dentro de los bucles internos.
*   **Configuración en `~/.iprimos_config`:** incluye `x`, checkboxes, RAM seleccionada, autoguardado, intervalo de autoguardado y pestaña activa.

---

### Los Métodos

#### 1. Fórmula Explícita de Riemann (Analítico)

Utiliza la **Función R(x)** de Riemann (serie de Gram) y le suma las correcciones de los primeros 10 **ceros no triviales de la función Zeta de Riemann**.

*   **Precisión:** aproximación asintótica; en C se muestra además el intervalo `[Inf, Sup]`.
*   **Nota técnica:** en C soporta hasta 47 dígitos con MPFR (256 bits). En Web usa `decimal.js` con 50 cifras.

#### 2. Algoritmo Combinatorio (Exacto)

Implementa el algoritmo **Lucy_Hedgehog** (variante optimizada de Meissel-Lehmer). No busca primos: actualiza un mapa dinámico de divisores.

*   **Precisión:** **exacta**.
*   **Complejidad:** O(x<sup>3/4</sup>).
*   **Límite:**
    *   Web: 10<sup>15</sup> por memoria RAM del navegador.
    *   C: hasta el límite de `uint64_t` (~1.84×10<sup>19</sup>), limitado por la RAM seleccionada y el espacio temporal de derrame. Si se excede, muestra “Límite excedido (RAM o > uint64)” y solo calcula la Fórmula Explícita.

#### 3. Método de Fusión (Híbrido)

Combina la Fórmula Explícita con el Combinatorio: usa Riemann para estimar y el Combinatorio para obtener el entero exacto.

---

## 🛠️ Cómo usarlo

### Versión Web

No necesita instalación.

1. Clona el repositorio:
    ```bash
    git clone https://github.com/xelirse/iprimos_html.git
    ```
2. Abre `index.html` en un navegador moderno.
3. Introduce un número, selecciona los métodos y pulsa **Calcular**.

### Versión C + SDL2

La carpeta `iprimos_c` contiene:

*   `main.c`: inicialización SDL y bucle principal.
*   `app.c/h`: estado global, layout y opciones de RAM y autoguardado.
*   `fonts.c/h`: carga de fuentes TTF.
*   `util.c/h`: tiempo, texto, rectángulos y formateo de números y duraciones.
*   `input.c/h`: edición de texto y portapapeles.
*   `math_ops.c/h`: MPFR, Lucy_Hedgehog y estimación de trabajo.
*   `blockstore.c/h`: bloques comprimidos, caché, derrame y serialización.
*   `sessions.c/h`: guardado, listado, carga y liberación de sesiones.
*   `config.c/h`: persistencia en `~/.iprimos_config`.
*   `events.c/h`: eventos de ratón/teclado, pestañas y lanzamiento de cálculos.
*   `ui.c/h`: dibujo de toda la interfaz.
*   `worker.c/h`: variables compartidas entre hilo e interfaz.
*   `Makefile`: compilación con detección automática de `.c` y objetos en `obj/`.

**Dependencias:**

*   Compilador de C (GCC/Clang)
*   SDL2 y SDL2_ttf
*   MPFR (y GMP)
*   pkg-config

**Linux (Ubuntu/Debian):**

```bash
sudo apt update
sudo apt install build-essential libsdl2-dev libsdl2-ttf-dev libmpfr-dev pkg-config
cd iprimos_c
make
./iprimos
```

**macOS (Homebrew):**

```bash
brew install sdl2 sdl2_ttf mpfr pkg-config
cd iprimos_c
make
./iprimos
```

**Windows (MSYS2):**

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_ttf mingw-w64-x86_64-mpfr pkgconf
cd iprimos_c
make
./iprimos.exe
```

El `Makefile` usa `$(wildcard *.c)`, coloca los `.o` en `obj/` y genera dependencias `.d` con `-MMD -MP`, además de enlazar `-lm` al final.

---

## 💾 Sesiones y reanudación (C + SDL2)

*   Las sesiones se guardan en `sesiones/sesion_<x>.bin` dentro del directorio de ejecución.
*   Cada archivo incluye cabecera (`IPRSESS1`), estado de los checkboxes, resultado explícito con cotas, tiempos y los bloques comprimidos de `small` y `large`.
*   En la pestaña **Sesiones**:
    *   Marcar **Autoguardar** y elegir el intervalo (15 min, 30 min, 1 h, 3 h, 6 h o 12 h).
    *   **Guardar sesión ahora**: guarda inmediatamente; si hay un cálculo en curso, solicita el guardado en el siguiente punto seguro.
    *   **Liberar sesión**: destruye `g_resume_small` y `g_resume_large` y libera la RAM.
    *   Hacer clic en una sesión la carga; la sesión actual queda resaltada en bordó.
*   Al reanudar, Lucy_Hedgehog continúa desde `p + 1` usando los bloques restaurados.

---

## 🧠 Detalles Matemáticos

### Fórmula Explícita y cotas

La fórmula usada es:

```text
π(x) ≈ R(x) - Σ R(x^ρ)
```

Donde `R(x)` es el término principal de la serie de Gram y `ρ` son los ceros no triviales de Zeta (`1/2 + iγ`); se usan los primeros 10 valores de `γ`.

Para acotar el error en C se combinan:

*   Cota de Schoenfeld para `x ≥ 2657`: `|π(x) - li(x)| < √x · ln x / (8π)`.
*   Diferencia `li(x) - R(x)` y truncamiento de ceros, acotada con `Σ 1/(γ² + 1/4) ≈ 0.0230957`.
*   Para `x < 2657`, cálculo exacto de `π(x)` por división trivial y cota `|Res - π(x)| + 1`.

Con eso se obtienen `Inf = Res - E` y `Sup = Res + E`.

### Algoritmo Combinatorio

`primeCountCombinatorialAsync(n)` (Web) y `comb_worker` (C) usan la estructura de *Lucy_Hedgehog*, que actualiza valores para los cocientes `⌊n/i⌋` sin almacenar primos.

En C, `small` y `large` viven en `BlockStore`:

*   Bloques de 1024 entradas.
*   Compresión delta + zigzag + varint (con modo raw de respaldo).
*   Caché de 512 bloques en RAM.
*   Derrame a archivo temporal si se supera el límite de RAM.
*   Liberación definitiva de bloques cuando `p` los deja fuera del rango activo.

---

## 📈 Rendimiento y Limitaciones

| Método | Exactitud | Velocidad | Límite práctico |
| :--- | :--- | :--- | :--- |
| **Explícito (Web)** | Aproximada (50 cifras) | Inmediata | Longitud de la entrada |
| **Explícito (C)** | Aproximada con `Inf/Sup` | Inmediata | 47 dígitos |
| **Combinatorio (Web)** | **100% Exacta** | Rápida | 10<sup>15</sup> (RAM del navegador) |
| **Combinatorio (C)** | **100% Exacta** | Rápida | `uint64_t` (~1.84×10<sup>19</sup>), RAM seleccionada + derrame |
| **Fusión** | **100% Exacta** | Rápida | Usa Combinatorio + validación |

> **⚠️ Advertencia:** Si el número supera `uint64_t` o la RAM seleccionada resulta insuficiente incluso con compresión y derrame, el Combinatorio se detiene de forma segura y solo se muestra la Fórmula Explícita.

---

## 💻 Tecnologías utilizadas

**Versión Web:**

*   HTML5, Vanilla JavaScript, CSS3 nativo
*   Decimal.js (CDN) para 50 cifras
*   Web Storage API y Performance API

**Versión C:**

*   C (C99 o superior)
*   SDL2 / SDL2_ttf
*   MPFR (precisión arbitraria) y GMP
*   SDL_Thread (cálculo asíncrono)
*   `BlockStore` propio con compresión delta+varint y derrame a archivo temporal

---

## 🤝 Contribuciones

Las contribuciones son bienvenidas. Se puede optimizar aún más el uso de memoria del método combinatorio, añadir más ceros de Zeta precalculados o ampliar la interfaz de sesiones.

## 📄 Licencia

Este proyecto está liberado al **Dominio Público** (Public Domain) bajo la licencia **Unlicense** / **CC0**.

No hay restricciones de copyright. Puedes copiar, modificar, distribuir y usar este código para cualquier propósito, comercial o no comercial, sin pedir permiso ni dar crédito.
