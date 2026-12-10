<?php
/**
 * display_text_helper.php — texto de jogador que aparece para outros (auditoria rodada 17).
 *
 * Nome/tag/descrição de guilda e assunto/corpo de correio aceitavam qualquer caractere: quebra de
 * linha (forjar linhas no nameplate/janela), invisíveis (U+200B), inversão de direção (U+202E, faz o
 * texto "ler" diferente do que é) e UTF-8 inválido.
 */

/**
 * Limpa o texto: UTF-8 inválido = null; caracteres de formato (\p{Cf}: invisíveis, bidi, BOM) somem;
 * controle vira espaço (no multilinha o \n fica, no máximo 2 seguidos); espaços repetidos viram um.
 * Corta em $maxChars caracteres.
 */
function umbra_clean_display_text(string $text, int $maxChars, bool $multiline = false): ?string
{
    if (!mb_check_encoding($text, 'UTF-8')) {
        return null;
    }
    $text = str_replace(["\r\n", "\r"], "\n", $text);
    $text = preg_replace('/\p{Cf}+/u', '', $text);
    if ($multiline) {
        $text = preg_replace('/[^\P{Cc}\n]/u', ' ', $text);
        $text = preg_replace('/[ \t]+/u', ' ', $text);
        $text = preg_replace("/ *\n */u", "\n", $text);
        $text = preg_replace("/\n{3,}/u", "\n\n", $text);
    } else {
        $text = preg_replace('/\p{Cc}/u', ' ', $text);
        $text = preg_replace('/\s+/u', ' ', $text);
    }
    if (!is_string($text)) {
        return null;
    }
    return mb_substr(trim($text), 0, $maxChars, 'UTF-8');
}

/**
 * Nome que se passa por equipe do jogo ("GM_Suporte", "Admin", "Sistema"): usado em whisper para
 * pedir senha. Vale para personagem e guilda. Compara palavras (separadas por _ , espaço ou dígito)
 * e o começo do nome só com letras.
 */
function umbra_is_reserved_name(string $name): bool
{
    static $words = [
        'gm', 'adm', 'admin', 'mod', 'staff', 'dev', 'sys', 'sistema', 'system', 'suporte', 'support',
        'oficial', 'official', 'moderador', 'moderator', 'administrador', 'administrator', 'umbra',
    ];
    static $prefixes = [
        'admin', 'administra', 'moderador', 'moderator', 'suporte', 'support', 'sistema', 'system',
        'staff', 'oficial', 'official', 'gamemaster', 'umbraeternum',
    ];
    $lower = mb_strtolower($name, 'UTF-8');
    foreach (preg_split('/[^\p{L}]+/u', $lower, -1, PREG_SPLIT_NO_EMPTY) ?: [] as $w) {
        if (in_array($w, $words, true)) {
            return true;
        }
    }
    $letters = preg_replace('/[^\p{L}]/u', '', $lower) ?? '';
    foreach ($prefixes as $p) {
        if (strncmp($letters, $p, strlen($p)) === 0) {
            return true;
        }
    }
    return false;
}
