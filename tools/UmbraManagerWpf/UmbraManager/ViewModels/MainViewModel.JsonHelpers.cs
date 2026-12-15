using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Windows;
using System.Windows.Threading;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using LiveChartsCore;
using LiveChartsCore.SkiaSharpView;
using LiveChartsCore.SkiaSharpView.Painting;
using SkiaSharp;
using UmbraManager.Models;
using UmbraManager.Models.Editors;
using UmbraManager.Services;
using UmbraManager.Views;

namespace UmbraManager.ViewModels;

/// <summary>Leitura tolerante de JSON do PHP/zone (tipos que chegam como string, número ou bool).</summary>
public partial class MainViewModel
{
    private static bool TryGetBool(JsonElement v) => v.ValueKind switch
    {
        JsonValueKind.True => true,
        JsonValueKind.False => false,
        JsonValueKind.Number => v.TryGetInt32(out var n) ? n != 0 : v.GetDouble() != 0,
        JsonValueKind.String => v.GetString() == "1" || string.Equals(v.GetString(), "true", StringComparison.OrdinalIgnoreCase),
        _ => false
    };

    private static bool TryGetBoolProp(JsonElement obj, string prop) =>
        obj.TryGetProperty(prop, out var v) && TryGetBool(v);

    private static int TryGetIntProp(JsonElement obj, string prop)
    {
        if (!obj.TryGetProperty(prop, out var v)) return 0;
        return v.ValueKind switch
        {
            JsonValueKind.Number => v.TryGetInt32(out var n) ? n : (int)v.GetDouble(),
            JsonValueKind.String => int.TryParse(v.GetString(), System.Globalization.NumberStyles.Any, System.Globalization.CultureInfo.InvariantCulture, out var n) ? n : 0,
            _ => 0
        };
    }

    private static string TryGetStringProp(JsonElement obj, string prop) =>
        obj.TryGetProperty(prop, out var v) && v.ValueKind == JsonValueKind.String ? v.GetString() ?? "" : "";

    private static float TryGetFloatProp(JsonElement obj, string prop)
    {
        if (!obj.TryGetProperty(prop, out var v)) return 0;
        return v.ValueKind switch
        {
            JsonValueKind.Number => (float)v.GetDouble(),
            JsonValueKind.String => float.TryParse(v.GetString(), System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out var f) ? f : 0,
            _ => 0
        };
    }

    private static double TryGetDoubleProp(JsonElement obj, string prop)
    {
        if (!obj.TryGetProperty(prop, out var v)) return 0;
        return v.ValueKind switch
        {
            JsonValueKind.Number => v.GetDouble(),
            // DECIMAL do MySQL chega como texto ("0.2500"); sem cultura fixa o pt-BR lia 2500.
            JsonValueKind.String => DecimalInput.ParseOrDefault(v.GetString()),
            _ => 0
        };
    }
}
