# 🧮 iprimos_html - Calculadora de π(x) sin Criba

![HTML5](https://img.shields.io/badge/HTML5-E34F26?style=for-the-badge&logo=html5&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-F7DF1E?style=for-the-badge&logo=javascript&logoColor=black)
![CSS3](https://img.shields.io/badge/CSS3-1572B6?style=for-the-badge&logo=css3&logoColor=white)
![License: Public Domain](https://img.shields.io/badge/License-Public_Domain-brightgreen.svg?style=for-the-badge)

Una herramienta web interactiva y de código abierto que calcula la función contadora de números primos **π(x)** de forma exacta y aproximada **sin utilizar la Criba de Eratóstenes** ni iterar sobre los números primos.

El proyecto está construido en un solo archivo `index.html` con una interfaz nativa en CSS y Vanilla JavaScript. Implementa tres enfoques matemáticos y computacionales avanzados, incluyendo cálculo asíncrono para evitar el bloqueo del navegador y soporte de alta precisión.

---

## 🚀 Características

*   **Tres métodos de cálculo:** Explícito (Riemann), Combinatorio (Lucy_Hedgehog) y Fusión.
*   **Alta precisión (BigFloat):** La Fórmula Explícita utiliza `decimal.js` para garantizar hasta 50 cifras de precisión, mostrando los resultados con 4 decimales.
*   **Diseño en 4 filas:** Interfaz optimizada para facilitar la lectura, con el número original en la primera fila y los tres métodos a continuación.
*   **Actualización en vivo:** El número original se formatea y actualiza automáticamente mientras se escribe.
*   **Agrupación personalizable:** Un *checkbox* permite agrupar visualmente los números en bloques de 3 dígitos (miles) o de 6 dígitos (millones/millares de millones).
*   **Cálculo asíncrono:** El algoritmo combinatorio cede el control al navegador, permitiendo ver el progreso en tiempo real y **cancelar** la operación en cualquier momento.
*   **Estadísticas detalladas:** Muestra porcentaje de progreso, rango de primos actual, tiempo transcurrido, tiempo restante (mínimo y máximo) y fechas exactas de inicio y fin estimado (formato `DD/MM/YYYY HH:MM:SS`).
*   **Persistencia:** El valor de `x`, el estado de los *checkboxes* y la preferencia de agrupación se guardan en el `localStorage`.
*   **Cero dependencias de UI:** No utiliza frameworks CSS ni librerías de interfaz externas.

### Los Métodos

#### 1. Fórmula Explícita de Riemann (Analítico)
Utiliza la **Función R(x)** de Riemann, calculada mediante la Serie de Gram, y le suma las correcciones de los primeros 10 **ceros no triviales de la función Zeta de Riemann**.
*   **Precisión:** Altísima aproximación asintótica (error < 0.04%).
*   **Nota técnica:** Al usar `decimal.js`, soporta números de entrada de hasta 50 dígitos sin perder precisión, aunque el resultado final sea un decimal aproximado, no un entero exacto.

#### 2. Algoritmo Combinatorio (Exacto)
Implementa el algoritmo **Lucy_Hedgehog** (una variante optimizada del algoritmo de Meissel-Lehmer). En lugar de buscar primos, cuenta las actualizaciones en un mapa dinámico de divisores. Al ser asíncrono, reporta su progreso basándose en el divisor `p` actual frente al límite `r`.
*   **Precisión:** **Exacta**.
*   **Complejidad:** $\mathcal{O}(x^{3/4})$.
*   **Límite:** Debido al uso de memoria RAM para almacenar los mapas, está limitado a valores de hasta $10^{15}$.

#### 3. Método de Fusión (Híbrido)
Combina la velocidad de la Fórmula Explícita con la certeza del Método Combinatorio. Usa Riemann para estimar el valor y el Combinatorio para validar y obtener el entero exacto.

---

## 🛠️ Cómo usarlo

No necesitas instalar nada. Es un archivo HTML estático.

1. Clona este repositorio:
    ```bash
    git clone https://github.com/xelirse/iprimos_html.git
    ```
2. Abre el archivo `index.html` en cualquier navegador moderno (Chrome, Firefox, Edge, Safari).
3. Introduce un número (por ejemplo, `20931457`), selecciona los métodos deseados y presiona **Calcular**. Si el cálculo es largo, puedes presionar **Cancelar**.

*(También puedes desplegarlo fácilmente usando GitHub Pages desde la configuración del repositorio).*

---

## 🧠 Detalles Matemáticos

### La Fórmula Explícita
La fórmula utilizada para aproximar π(x) es:

$$
\pi(x) \approx R(x) - \sum_{\rho} R(x^\rho)
$$

Donde:
*   $R(x)$ es el término principal calculado con la serie de Gram.
*   $\rho$ son los ceros no triviales de la función Zeta ($\frac{1}{2} + i\gamma$). En el código, se usan los primeros 10 valores de $\gamma$.

### El Algoritmo Combinatorio
El método `primeCountCombinatorialAsync(n)` utiliza una estructura de datos basada en el algoritmo de *Lucy_Hedgehog*, que calcula iterativamente los valores de la función de conteo de primos para los cocientes $\lfloor n/i \rfloor$, logrando el valor exacto sin almacenar un solo número primo.

---

## 📈 Rendimiento y Limitaciones

| Método | Exactitud | Velocidad | Límite Práctico |
| :--- | :--- | :--- | :--- |
| **Explícito** | Aproximada (50 cifras) | Inmediata | Depende de la longitud de la entrada |
| **Combinatorio** | **100% Exacta** | Rápida | $10^{15}$ (limitado por memoria RAM) |
| **Fusión** | **100% Exacta** | Rápida | Usa Combinatorio + validación |

> **⚠️ Advertencia:** Si intentas calcular un número mayor a $10^{15}$, el método combinatorio fallará o colapsará el navegador por falta de memoria. La aplicación mostrará un aviso y solo calculará la Fórmula Explícita.

---

## 💻 Tecnologías utilizadas

*   **HTML5** (Semántico)
*   **Vanilla JavaScript** (Sin frameworks, matemáticas puras y asincronía)
*   **CSS3 Nativo** (Variables CSS, Flexbox, Grid)
*   **Decimal.js** (Librería externa vía CDN exclusivamente para precisión de 50 cifras en el método Explícito)
*   **Web Storage API** (`localStorage` para preferencias y estado)
*   **Performance API** (`performance.now()` para el control preciso del tiempo)

---

## 🤝 Contribuciones

Las contribuciones son bienvenidas. Si deseas optimizar el uso de memoria del método combinatorio para superar el límite de $10^{15}$, o si deseas añadir más ceros de Zeta precalculados, ¡siéntete libre de hacer un Pull Request!

## 📄 Licencia

Este proyecto está liberado al **Dominio Público** (Public Domain) bajo la licencia **Unlicense** / **CC0**. 

No hay restricciones de copyright. Puedes copiar, modificar, distribuir y usar este código para cualquier propósito, comercial o no comercial, sin pedir permiso ni dar crédito.
