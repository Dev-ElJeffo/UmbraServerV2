using System.Text.Json.Nodes;

namespace UmbraManager.Services;

public static class GmCommandLineParser
{
    public static (string Command, JsonObject Args) Parse(string input)
    {
        var tokens = Tokenize(input);
        if (tokens.Count == 0)
            return ("", new JsonObject());

        var args = new JsonObject();
        var freeText = new List<string>();
        for (var i = 1; i < tokens.Count; i++)
        {
            var token = tokens[i];
            var eqIndex = token.IndexOf('=');
            if (eqIndex <= 0)
            {
                // Texto solto (ex.: "broadcast Servidor reinicia em 5 min"): vira message no fim.
                freeText.Add(token);
                continue;
            }

            var key = token[..eqIndex].Trim();
            var rawValue = token[(eqIndex + 1)..].Trim();
            if (string.IsNullOrWhiteSpace(key))
                continue;

            args[key] = ParseValue(rawValue);
        }

        if (freeText.Count > 0 && !args.ContainsKey("message"))
            args["message"] = string.Join(" ", freeText);

        return (tokens[0], args);
    }

    private static JsonNode? ParseValue(string raw)
    {
        if (string.IsNullOrWhiteSpace(raw))
            return "";

        if (bool.TryParse(raw, out var booleanValue))
            return booleanValue;

        if (int.TryParse(raw, System.Globalization.NumberStyles.Integer, System.Globalization.CultureInfo.InvariantCulture, out var intValue))
            return intValue;

        // Windows em pt-BR: double.TryParse sem cultura lia "100.5" como 1005.
        if (DecimalInput.TryParse(raw, out var doubleValue))
            return doubleValue;

        if ((raw.StartsWith("{") && raw.EndsWith("}")) || (raw.StartsWith("[") && raw.EndsWith("]")))
        {
            try
            {
                return JsonNode.Parse(raw);
            }
            catch
            {
            }
        }

        return raw;
    }

    private static List<string> Tokenize(string input)
    {
        var tokens = new List<string>();
        if (string.IsNullOrWhiteSpace(input))
            return tokens;

        var current = new System.Text.StringBuilder();
        var quote = '\0';

        foreach (var ch in input)
        {
            if (quote == '\0' && char.IsWhiteSpace(ch))
            {
                FlushCurrent(tokens, current);
                continue;
            }

            if (ch is '"' or '\'')
            {
                if (quote == '\0')
                {
                    quote = ch;
                    continue;
                }

                if (quote == ch)
                {
                    quote = '\0';
                    continue;
                }
            }

            current.Append(ch);
        }

        FlushCurrent(tokens, current);
        return tokens;
    }

    private static void FlushCurrent(List<string> tokens, System.Text.StringBuilder current)
    {
        if (current.Length == 0)
            return;

        tokens.Add(current.ToString());
        current.Clear();
    }
}

/// <summary>
/// Leitura de decimais independente da cultura do Windows (o PHP manda "0.2500"; o operador
/// pode digitar "0,25"). Ponto é sempre decimal; vírgula vale como decimal quando não há ponto;
/// com os dois, o último separador é o decimal ("1.234,5" ou "1,234.5"). Sem separador de milhar solto.
/// </summary>
public static class DecimalInput
{
    public static bool TryParse(string? raw, out double value)
    {
        value = 0;
        if (string.IsNullOrWhiteSpace(raw)) return false;
        var s = raw.Trim();
        var dot = s.LastIndexOf('.');
        var comma = s.LastIndexOf(',');
        if (dot >= 0 && comma >= 0)
            s = comma > dot ? s.Replace(".", "").Replace(',', '.') : s.Replace(",", "");
        else if (comma >= 0)
            s = s.Replace(',', '.');
        return double.TryParse(s, System.Globalization.NumberStyles.Float,
            System.Globalization.CultureInfo.InvariantCulture, out value);
    }

    public static double ParseOrDefault(string? raw, double fallback = 0) =>
        TryParse(raw, out var v) ? v : fallback;
}
