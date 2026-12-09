# Evaluacion de algoritmos

El repositorio compara cuatro algoritmos exactos sobre matrices cuadradas de enteros arbitrariamente grandes:

1. Multiplicacion convencional.
2. Multiplicacion convencional por bloques, para mejorar la localidad de cache.
3. Winograd clasico, que reduce multiplicaciones a costa de mas sumas y temporales.
4. Strassen, con siete multiplicaciones recursivas por nivel.

La multiplicacion convencional, por bloques y Winograd tienen complejidad asintotica `Theta(n^3)`. Strassen tiene complejidad `Theta(n^log2(7))`, aproximadamente `Theta(n^2.807)`. Para enteros GMP hay que multiplicar estas expresiones por el coste de las operaciones sobre `b` bits.

No se espera que los algoritmos teoricos de Coppersmith-Winograd y posteriores sean mejores en la practica para este proyecto: aunque reducen el exponente asintotico, tienen constantes, complejidad de implementacion y requisitos de tamano que los hacen inadecuados frente a Strassen.

El punto de cruce debe determinarse experimentalmente. En matrices pequenas, el convencional o el bloqueado suelen ganar porque Strassen paga el coste de crear submatrices, sumar y copiar. En matrices grandes y con enteros de muchos digitos, la reduccion de multiplicaciones de Strassen puede compensar esos costes.
