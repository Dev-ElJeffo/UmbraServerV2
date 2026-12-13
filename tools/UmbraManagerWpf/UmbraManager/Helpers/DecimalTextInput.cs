using System.Reflection;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Input;

namespace UmbraManager.Helpers;

/// <summary>
/// Campos decimais do painel inteiro (sem mexer em cada XAML). Dois problemas que isso resolve:
/// <list type="number">
/// <item>Com UpdateSourceTrigger=PropertyChanged, digitar "0." virava 0 e o WPF reescrevia a caixa
/// como "0" (o ponto sumia: não dava para digitar 0,25 no loot). Resolvido desligando
/// KeepTextBoxDisplaySynchronizedWithTextProperty antes de criar qualquer TextBox.</item>
/// <item>As ligações usam en-US: "0,25" virava 25 (vírgula = milhar). Numa caixa ligada a
/// double/float/decimal, a vírgula digitada ou colada vira ponto.</item>
/// </list>
/// Chamar <see cref="Install"/> uma vez no início do App, antes da primeira janela.
/// </summary>
public static class DecimalTextInput
{
    private static bool _installed;

    public static void Install()
    {
        if (_installed) return;
        _installed = true;
        FrameworkCompatibilityPreferences.KeepTextBoxDisplaySynchronizedWithTextProperty = false;
        EventManager.RegisterClassHandler(typeof(TextBox), UIElement.PreviewTextInputEvent,
            new TextCompositionEventHandler(OnPreviewTextInput));
        EventManager.RegisterClassHandler(typeof(TextBox), DataObject.PastingEvent,
            new DataObjectPastingEventHandler(OnPasting));
    }

    private static void OnPreviewTextInput(object sender, TextCompositionEventArgs e)
    {
        if (e.Text != "," || sender is not TextBox tb || !IsBoundToDecimal(tb)) return;
        e.Handled = true;
        InsertText(tb, ".");
    }

    private static void OnPasting(object sender, DataObjectPastingEventArgs e)
    {
        if (sender is not TextBox tb || !IsBoundToDecimal(tb)) return;
        if (e.DataObject.GetData(DataFormats.UnicodeText) is not string text || !text.Contains(',')) return;
        e.CancelCommand();
        // "1.234,5" -> 1234.5; "0,25" -> 0.25 (mesma regra do DecimalInput).
        var normalized = UmbraManager.Services.DecimalInput.TryParse(text, out var v)
            ? v.ToString("R", System.Globalization.CultureInfo.InvariantCulture)
            : text.Replace(',', '.');
        InsertText(tb, normalized);
    }

    private static void InsertText(TextBox tb, string text)
    {
        var start = tb.SelectionStart;
        tb.SelectedText = text;
        tb.SelectionLength = 0;
        tb.CaretIndex = start + text.Length;
    }

    /// <summary>true se o Text da caixa está ligado a uma propriedade double/float/decimal (anuláveis inclusive).</summary>
    public static bool IsBoundToDecimal(TextBox tb)
    {
        var expr = BindingOperations.GetBindingExpression(tb, TextBox.TextProperty);
        var source = expr?.ResolvedSource;
        var name = expr?.ResolvedSourcePropertyName;
        if (source == null || string.IsNullOrEmpty(name)) return false;
        var prop = source.GetType().GetProperty(name, BindingFlags.Public | BindingFlags.Instance);
        var t = prop?.PropertyType;
        if (t == null) return false;
        t = Nullable.GetUnderlyingType(t) ?? t;
        return t == typeof(double) || t == typeof(float) || t == typeof(decimal);
    }
}
