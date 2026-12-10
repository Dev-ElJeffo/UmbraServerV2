<?php
/**
 * input_int_helper.php — inteiro estrito vindo do corpo JSON (auditoria rodada 15).
 *
 * Por que: `$v <= 0` antes do `(int)` deixava passar float gigante (1.8e19 > 0) que o cast transforma
 * em negativo (dá a volta em 64 bits), e fração (2.5) passava nas comparações e era arredondada pelo
 * MySQL ao gravar em coluna INT (dividir 10 com 2.5 gravava 8 + 3 = 11).
 *
 * Aceita: int; string só de dígitos (com sinal opcional, até 18 dígitos); float sem parte fracionária
 * dentro de ±1e15 (JSON "5.0"). Qualquer outra coisa devolve null.
 */

function umbra_strict_int($value): ?int
{
    if (is_int($value)) {
        return $value;
    }
    if (is_string($value)) {
        $v = trim($value);
        return preg_match('/^-?\d{1,18}$/', $v) === 1 ? (int)$v : null;
    }
    if (is_float($value) && is_finite($value) && floor($value) === $value && abs($value) <= 1e15) {
        return (int)$value;
    }
    return null;
}
