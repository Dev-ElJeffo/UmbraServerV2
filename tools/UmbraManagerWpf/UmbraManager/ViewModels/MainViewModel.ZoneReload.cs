using System.Windows;
using UmbraManager.Services;

namespace UmbraManager.ViewModels;

/// <summary>
/// Ponto único de "salvou no MySQL → recarrega nas zones". Todo reload passa por aqui e é confirmado
/// pela resposta da zone (AdminChannelHub.SendConfirmedAsync: success + data.ok), não só enviado.
/// </summary>
public partial class MainViewModel
{
    /// <summary>
    /// Manda os comandos às zones autenticadas e devolve um resumo para o StatusText.
    /// Sem zone conectada, devolve o aviso de que a mudança vale após reload ou restart.
    /// </summary>
    private async Task<string> ReloadZonesAfterEditAsync(params string[] commands)
    {
        var (summary, _, _) = await RunZoneReloadAsync(commands);
        return summary;
    }

    /// <summary>Botões "Recarregar no zone": mesmo fluxo, com diálogo no fim.</summary>
    private async Task ReloadOnZonesManualAsync(string dialogTitle, string extraNote, params string[] commands)
    {
        var (summary, _, zonesTotal) = await RunZoneReloadAsync(commands);
        StatusText = zonesTotal == 0 ? summary : $"{summary} {extraNote}".Trim();
        MessageBox.Show(StatusText, dialogTitle);
    }

    private async Task<(string Summary, int ZonesOk, int ZonesTotal)> RunZoneReloadAsync(string[] commands)
    {
        var zones = GetAuthenticatedZoneServices();
        var cmdText = string.Join(" + ", commands);
        if (zones.Count == 0)
            return ($"Nenhuma zone conectada no AdminHub: vale após {cmdText} ou restart da zone.", 0, 0);
        var ok = 0;
        var fail = new List<string>();
        foreach (var z in zones)
        {
            var zoneOk = true;
            foreach (var cmd in commands)
            {
                var (zok, zmsg) = await AdminHub.SendConfirmedAsync(z, cmd, null, 8000);
                if (!zok)
                {
                    zoneOk = false;
                    fail.Add($"{z}:{cmd} ({zmsg})");
                    AppendGm($"[{z}] {cmd} falhou: {zmsg}");
                }
            }
            if (zoneOk) ok++;
        }
        Audit.Log(AppConfig.Instance.AdminUsername, "zone_reload", $"{cmdText} zones_ok={ok}/{zones.Count}");
        var summary = $"{cmdText} em {ok}/{zones.Count} zone(s)." +
                      (fail.Count > 0 ? $" Sem confirmação: {string.Join(", ", fail)}." : "");
        return (summary, ok, zones.Count);
    }
}
