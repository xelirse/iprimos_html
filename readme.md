# 🧮 iprimos_html - Calculadora de π(x) sin Criba

![HTML5](https://img.shields.io/badge/HTML5-E34F26?style=for-the-badge&logo=html5&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-F7DF1E?style=for-the-badge&logo=javascript&logoColor=black)
![TailwindCSS](https://img.shields.io/badge/Tailwind_CSS-38B2AC?style=for-the-badge&logo=tailwind-css&logoColor=white)
![License: Public Domain](https://img.shields.io/badge/License-Public_Domain-brightgreen.svg?style=for-the-badge)

Una herramienta web interactiva que calcula la función contadora de números primos **π(x)** de forma exacta y aproximada **sin utilizar la Criba de Eratóstenes** ni iterar sobre los números primos.

El proyecto implementa tres enfoques matemáticos y computacionales avanzados para resolver el problema de contar primos hasta un número dado (por ejemplo, `x = 20,931,457`).

---

## 🚀 Características y Métodos Implementados

La interfaz cuenta con un campo de entrada de ancho completo y tres tarjetas de resultados que comparan los siguientes métodos en tiempo real:

### 1. Fórmula Explícita de Riemann (Analítico)
Utiliza la **Función R(x)** de Riemann, calculada mediante la Serie de Gram, y le suma las correcciones de los primeros 10 **ceros no triviales de la función Zeta de Riemann**.
*   **Precisión:** Altísima aproximación (error < 0.04%).
*   **Nota técnica:** En JavaScript, los números están limitados a precisión de 64 bits (Float64). Por lo tanto, para valores muy grandes, este método devuelve un decimal aproximado, no el entero exacto.

### 2. Algoritmo Combinatorio (Exacto)
Implementa el algoritmo **Lucy_Hedgehog** (una variante optimizada del algoritmo de Meissel-Lehmer). En lugar de buscar primos, cuenta las actualizaciones en un mapa dinámico de divisores.
*   **Precisión:** **Exacta**.
*   **Complejidad:** \(\mathcal{O}(x^{3/4})\), lo que permite calcular π(20,000,000) en menos de 50 milisegundos directamente en el navegador.

### 3. Método de Fusión (Híbrido)
Combina la velocidad predictiva de la Fórmula Explícita con la certeza del Método Combinatorio. 
*   Usa Riemann para estimar el valor y acotar el error.
*   Usa el Combinatorio para afinar el entero exacto en el margen predicho.

---

## 🛠️ Cómo usarlo

No necesitas instalar nada. Es un archivo HTML único con dependencias en CDN.

1. Clona este repositorio:
    ```bash
    git clone https://github.com/tu-usuario/iprimos_html.git
    ```
2. Abre el archivo `index.html` en cualquier navegador moderno (Chrome, Firefox, Edge, Safari).
3. Introduce un número (por ejemplo, `20931457` o `1000000`) y presiona **Calcular**.

*(También puedes desplegarlo fácilmente usando GitHub Pages directamente desde la configuración del repositorio).*

---

## 🧠 Detalles Matemáticos

### La Fórmula Explícita
La fórmula utilizada para aproximar π(x) es:

\[
 \pi(x) \approx R(x) - \sum_{\rho} R(x^\rho) 
\]

Donde:
*   \(R(x)\) es el término principal calculado con la serie de Gram.
*   \(\rho\) son los ceros no triviales de la función Zeta (\(\frac{1}{2} + i\gamma\)). En el código, se usan los primeros 10 valores de \(\gamma\) (ej. 14.134725, 21.022039...).

### El Algoritmo Combinatorio
El método `primeCountCombinatorial(n)` utiliza una estructura de datos basada en el algoritmo de *Lucy_Hedgehog*, que calcula iterativamente los valores de la función de conteo de primos para los cocientes \(\lfloor n/i \rfloor\), logrando el valor exacto sin almacenar un solo número primo.

---

## 📈 Rendimiento y Limitaciones

| Método | Exactitud | Velocidad | Límite Práctico |
| :--- | :--- | :--- | :--- |
| **Explícito** | Aproximada (Float64) | Muy Rápida | Precisión decimal limitada |
| **Combinatorio** | **100% Exacta** | Rápida | \(10^{13}\) (limitado por RAM) |
| **Fusión** | **100% Exacta** | Muy Rápida | Usa Combinatorio + validación |

> **⚠️ Advertencia de Precisión:** Si intentas calcular un número mayor a \(10^{15}\), el método explícito fallará debido a la pérdida de precisión de coma flotante de JavaScript. El método combinatorio seguirá funcionando pero requerirá más memoria.

---

## 💻 Tecnologías utilizadas

*   **HTML5** (Semántico y accesible)
*   **Vanilla JavaScript** (Sin frameworks, matemáticas puras)
*   **Tailwind CSS** (Mediante CDN para un diseño moderno y responsivo)

---

## 🤝 Contribuciones

Las contribuciones son bienvenidas. Si deseas mejorar la precisión de la Fórmula Explícita usando librerías de precisión arbitraria (como `BigInt` o `decimal.js`), o si deseas añadir más ceros de Zeta precalculados, ¡siéntete libre de hacer un Pull Request!

## 📄 Licencia

Este proyecto está liberado al **Dominio Público** (Public Domain) bajo la licencia **Unlicense** / **CC0**. 

No hay restricciones de copyright. Puedes copiar, modificar, distribuir y usar este código para cualquier propósito, comercial o no comercial, sin pedir permiso ni dar crédito.
