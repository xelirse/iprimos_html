# 🧮 iprimos_html - Calculadora de π(x) sin Criba

![HTML5](https://img.shields.io/badge/HTML5-E34F26?style=for-the-badge&logo=html5&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-F7DF1E?style=for-the-badge&logo=javascript&logoColor=black)
![CSS3](https://img.shields.io/badge/CSS3-1572B6?style=for-the-badge&logo=css3&logoColor=white)
![License: Public Domain](https://img.shields.io/badge/License-Public_Domain-brightgreen.svg?style=for-the-badge)

Una herramienta web interactiva y de código abierto que calcula la función contadora de números primos **π(x)** de forma exacta y aproximada **sin utilizar la Criba de Eratóstenes** ni iterar sobre los números primos.

El proyecto está construido en un solo archivo `index.html` (sin dependencias externas, usando Vanilla JavaScript y CSS nativo) e implementa tres enfoques matemáticos y computacionales avanzados. Además, cuenta con un sistema de cálculo asíncrono que permite visualizar el progreso y cancelar la operación en tiempo real.

---

## 🚀 Características

*   **Tres métodos de cálculo:** Explícito (Riemann), Combinatorio (Lucy_Hedgehog) y Fusión.
*   **Cero dependencias:** No utiliza frameworks CSS ni librerías JS externas. Todo el diseño y la lógica son nativos.
*   **Cálculo asíncrono:** El algoritmo combinatorio cede el control al navegador periódicamente para evitar que la página se congele.
*   **Control total:** Botón de cancelación para detener cálculos prolongados de forma limpia.
*   **Estadísticas en tiempo real:** Muestra el porcentaje de progreso, el rango actual de primos procesados, el tiempo transcurrido, el tiempo restante estimado (con un margen de error del ±20%) y las fechas exactas de inicio y fin estimado.
*   **Persistencia:** El estado de los *checkboxes* y el último valor de *x* introducido se guardan automáticamente en el `localStorage` del navegador.
*   **Formato localizado:** Tiempos e indicadores adaptados al formato en español (uso de coma decimal, escalado automático de milisegundos a días, y fechas completas).
*   **Interfaz compacta y responsiva:** Diseñada para maximizar el espacio de pantalla.

### Los Métodos

#### 1. Fórmula Explícita de Riemann (Analítico)
Utiliza la **Función R(x)** de Riemann, calculada mediante la Serie de Gram, y le suma las correcciones de los primeros 10 **ceros no triviales de la función Zeta de Riemann**.
*   **Precisión:** Altísima aproximación (error < 0.04%).
*   **Nota técnica:** Limitado por la precisión de punto flotante de 64 bits (Float64) de JavaScript. Para valores muy grandes, devuelve un decimal aproximado, no el entero exacto.

#### 2. Algoritmo Combinatorio (Exacto)
Implementa el algoritmo **Lucy_Hedgehog** (una variante optimizada del algoritmo de Meissel-Lehmer). En lugar de buscar primos, cuenta las actualizaciones en un mapa dinámico de divisores. Al ser asíncrono, reporta su progreso basándose en el divisor `p` actual frente al límite `r`.
*   **Precisión:** **Exacta**.
*   **Complejidad:** $\mathcal{O}(x^{3/4})$, lo que permite calcular π(20,000,000) en milisegundos directamente en el navegador.

#### 3. Método de Fusión (Híbrido)
Combina la velocidad predictiva de la Fórmula Explícita con la certeza del Método Combinatorio. Usa Riemann para estimar el valor y el Combinatorio para obtener el entero exacto.

---

## 🛠️ Cómo usarlo

No necesitas instalar nada. Es un archivo HTML estático.

1. Clona este repositorio:
    ```bash
    git clone https://github.com/xelirse/iprimos_html.git
    ```
2. Abre el archivo `index.html` en cualquier navegador moderno (Chrome, Firefox, Edge, Safari).
3. Introduce un número (por ejemplo, `20931457` o `1000000`), selecciona los métodos que desees y presiona **Calcular**. Si el cálculo es largo, puedes presionar **Cancelar** en cualquier momento.

*(También puedes desplegarlo fácilmente usando GitHub Pages directamente desde la configuración del repositorio).*

---

## 🧠 Detalles Matemáticos

### La Fórmula Explícita
La fórmula utilizada para aproximar π(x) es:

$$
\pi(x) \approx R(x) - \sum_{\rho} R(x^\rho)
$$

Donde:
*   $R(x)$ es el término principal calculado con la serie de Gram.
*   $\rho$ son los ceros no triviales de la función Zeta ($\frac{1}{2} + i\gamma$). En el código, se usan los primeros 10 valores de $\gamma$ (ej. 14.134725, 21.022039...).

### El Algoritmo Combinatorio
El método `primeCountCombinatorialAsync(n)` utiliza una estructura de datos basada en el algoritmo de *Lucy_Hedgehog*, que calcula iterativamente los valores de la función de conteo de primos para los cocientes $\lfloor n/i \rfloor$, logrando el valor exacto sin almacenar un solo número primo.

---

## 📈 Rendimiento y Limitaciones

| Método | Exactitud | Velocidad | Límite Práctico |
| :--- | :--- | :--- | :--- |
| **Explícito** | Aproximada (Float64) | Inmediata | Precisión decimal limitada |
| **Combinatorio** | **100% Exacta** | Rápida | $10^{13}$ (limitado por memoria RAM) |
| **Fusión** | **100% Exacta** | Rápida | Usa Combinatorio + validación |

> **⚠️ Advertencia de Precisión:** Si intentas calcular un número mayor a $10^{15}$, el método explícito fallará debido a la pérdida de precisión de coma flotante de JavaScript. El método combinatorio seguirá funcionando pero requerirá más tiempo y memoria.

---

## 💻 Tecnologías utilizadas

*   **HTML5** (Semántico)
*   **Vanilla JavaScript** (Sin frameworks, matemáticas puras y asincronía)
*   **CSS3 Nativo** (Variables CSS, Flexbox, Grid, sin Tailwind ni Bootstrap)
*   **Web Storage API** (`localStorage` para preferencias y estado)
*   **Performance API** (`performance.now()` para el control preciso del tiempo)

---

## 🤝 Contribuciones

Las contribuciones son bienvenidas. Si deseas mejorar la precisión de la Fórmula Explícita usando librerías de precisión arbitraria (como `BigInt` o `decimal.js`), o si deseas añadir más ceros de Zeta precalculados, ¡siéntete libre de hacer un Pull Request!

## 📄 Licencia

Este proyecto está liberado al **Dominio Público** (Public Domain) bajo la licencia **Unlicense** / **CC0**. 

No hay restricciones de copyright. Puedes copiar, modificar, distribuir y usar este código para cualquier propósito, comercial o no comercial, sin pedir permiso ni dar crédito.
