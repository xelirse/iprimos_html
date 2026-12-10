# 🧮 iprimos_html - Calculadora de π(x) sin Criba

![HTML5](https://img.shields.io/badge/HTML5-E34F26?style=for-the-badge&logo=html5&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-F7DF1E?style=for-the-badge&logo=javascript&logoColor=black)
![CSS3](https://img.shields.io/badge/CSS3-1572B6?style=for-the-badge&logo=css3&logoColor=white)
![License: Public Domain](https://img.shields.io/badge/License-Public_Domain-brightgreen.svg?style=for-the-badge)

Una herramienta web interactiva y de código abierto que calcula la función contadora de números primos **π(x)** de forma exacta y aproximada **sin utilizar la Criba de Eratóstenes** ni iterar sobre los números primos.

El proyecto está construido en un solo archivo `index.html` (sin dependencias externas, usando Vanilla JavaScript y CSS nativo) e implementa tres enfoques matemáticos y computacionales avanzados. Cuenta con un sistema de cálculo asíncrono para procesos largos, control de progreso detallado y una interfaz optimizada para la lectura de grandes números.

---

## 🚀 Características

*   **Tres métodos de cálculo:** Explícito (Riemann), Combinatorio (Lucy_Hedgehog) y Fusión.
*   **Cero dependencias:** Todo el diseño y la lógica están hechos con CSS y JavaScript nativos.
*   **Cálculo asíncrono:** El algoritmo combinatorio cede el control al navegador para evitar que la página se congele, permitiendo cancelar la operación en cualquier momento.
*   **Estadísticas en tiempo real:** Muestra el porcentaje de progreso, el rango actual de primos procesados, tiempo transcurrido, tiempo restante estimado (con margen de error) y fechas exactas de inicio y fin estimado.
*   **Formateo de números personalizable:** Permite agrupar los números visualmente de a 3 dígitos (miles) o de a 6 dígitos (millones/millares de millones) mediante un *checkbox*.
*   **Actualización en vivo:** El número original se muestra formateado en su propia fila y se actualiza automáticamente mientras se escribe, sin necesidad de presionar "Calcular".
*   **Persistencia:** El valor de entrada, el estado de los *checkboxes* y la preferencia de agrupación se guardan en el `localStorage`.
*   **Formato localizado:** Tiempos adaptados al español (coma decimal, escalado de ms a días) y fechas con formato `DD/MM/YYYY HH:MM:SS`.
*   **Interfaz compacta:** Diseño en 4 filas para facilitar la lectura.

### Los Métodos

#### 1. Fórmula Explícita de Riemann (Analítico)
Utiliza la **Función R(x)** de Riemann, calculada mediante la Serie de Gram, y le suma las correcciones de los primeros 10 **ceros no triviales de la función Zeta de Riemann**.
*   **Precisión:** Altísima aproximación (error < 0.04%).
*   **Nota técnica:** Limitado por la precisión de punto flotante de 64 bits (Float64) de JavaScript. Devuelve un decimal aproximado, no el entero exacto.

#### 2. Algoritmo Combinatorio (Exacto)
Implementa el algoritmo **Lucy_Hedgehog** (una variante optimizada del algoritmo de Meissel-Lehmer). En lugar de buscar primos, cuenta las actualizaciones en un mapa dinámico de divisores. Al ser asíncrono, reporta su progreso basándose en el divisor `p` actual frente al límite `r`.
*   **Precisión:** **Exacta**.
*   **Complejidad:** $\mathcal{O}(x^{3/4})$.

#### 3. Método de Fusión (Híbrido)
Combina la velocidad de la Fórmula Explícita con la certeza del Método Combinatorio. Usa Riemann para estimar y el Combinatorio para validar y obtener el entero exacto.

---

## 🛠️ Cómo usarlo

No necesitas instalar nada. Es un archivo HTML estático.

1. Clona este repositorio:
    ```bash
    git clone https://github.com/xelirse/iprimos_html.git
    ```
2. Abre el archivo `index.html` en cualquier navegador moderno (Chrome, Firefox, Edge, Safari).
3. Introduce un número (por ejemplo, `20931457`), selecciona los métodos y presiona **Calcular**. Si el cálculo es largo, puedes presionar **Cancelar**.

*(También puedes desplegarlo usando GitHub Pages desde la configuración del repositorio).*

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
*   **CSS3 Nativo** (Variables CSS, Flexbox, Grid)
*   **Web Storage API** (`localStorage` para preferencias y estado)
*   **Performance API** (`performance.now()` para el control preciso del tiempo)

---

## 🤝 Contribuciones

Las contribuciones son bienvenidas. Si deseas mejorar la precisión de la Fórmula Explícita usando librerías de precisión arbitraria (como `BigInt` o `decimal.js`), o si deseas añadir más ceros de Zeta precalculados, ¡siéntete libre de hacer un Pull Request!

## 📄 Licencia

Este proyecto está liberado al **Dominio Público** (Public Domain) bajo la licencia **Unlicense** / **CC0**. 

No hay restricciones de copyright. Puedes copiar, modificar, distribuir y usar este código para cualquier propósito, comercial o no comercial, sin pedir permiso ni dar crédito.
