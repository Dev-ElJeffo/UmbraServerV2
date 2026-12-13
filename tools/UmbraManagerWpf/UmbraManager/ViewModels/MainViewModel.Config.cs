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

/// <summary>Editor do server.json: reload nas zones, save atômico com backup e validação.</summary>
public partial class MainViewModel
{
    [RelayCommand] private async Task ReloadConfigAsync()
    {
        if (MessageBox.Show("Enviar reload_config a todos servidores?", "Confirmar", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
            return;
        var results = await AdminHub.BroadcastConfirmedAsync("reload_config");
        var okCount = results.Count(r => r.Ok);
        var failed = results.Where(r => !r.Ok).Select(r => $"{r.ServiceId} ({r.Message})").ToList();
        Audit.Log(AppConfig.Instance.AdminUsername, "reload_config", $"ok={okCount}/{results.Count}" +
            (failed.Count > 0 ? $" falhas: {string.Join(", ", failed)}" : ""));
        ConfigStatus = results.Count == 0
            ? "reload_config não enviado: nenhum canal admin conectado."
            : $"reload_config aplicado em {okCount}/{results.Count} serviço(s)." +
              (failed.Count > 0 ? $" Falhas: {string.Join(", ", failed)}" : "");
    }

    [RelayCommand] private void SaveConfig()
    {
        try
        {
            if (ConfigModel != null)
                ConfigJson = ConfigModel.MergeInto(ConfigJson);
            JsonDocument.Parse(ConfigJson).Dispose();
            var path = AppConfig.Instance.AbsolutePath(AppConfig.Instance.ConfigPath);
            var backup = WriteConfigSafely(path, ConfigJson);
            var notes = AppConfig.Instance.ReloadServerJsonFromDisk();
            ConfigPreviewJson = MaskSecretsForPreview(ConfigJson);
            ConfigStatus = $"Salvo: {path}." + (backup != null ? $" Versão anterior: {backup}." : "") + $" {notes}";
            Audit.Log(AppConfig.Instance.AdminUsername, "save_config", path);
        }
        catch (JsonException ex)
        {
            ConfigStatus = $"JSON inválido: {ex.Message}";
        }
        catch (Exception ex)
        {
            ConfigStatus = $"Falha ao salvar a config: {ex.Message}";
        }
    }

    /// <summary>
    /// Grava server.json sem risco de deixá-lo pela metade: escreve num .tmp ao lado e troca os
    /// arquivos (File.Replace é atômico no mesmo volume NTFS). A versão anterior vai para
    /// %LOCALAPPDATA%\UmbraManager\config_backups (fora do repo: o arquivo tem segredos), 20 últimas.
    /// Devolve o caminho do backup, ou null se não havia arquivo.
    /// </summary>
    private static string? WriteConfigSafely(string path, string content)
    {
        string? backup = null;
        if (File.Exists(path))
        {
            var dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "UmbraManager", "config_backups");
            Directory.CreateDirectory(dir);
            backup = Path.Combine(dir, $"{Path.GetFileNameWithoutExtension(path)}_{DateTime.Now:yyyyMMdd_HHmmss}.json");
            File.Copy(path, backup, overwrite: true);
            foreach (var old in new DirectoryInfo(dir).GetFiles("*.json").OrderByDescending(f => f.LastWriteTimeUtc).Skip(20))
            {
                try { old.Delete(); } catch { /* backup antigo em uso: fica para a próxima */ }
            }
        }
        var tmp = path + ".tmp";
        File.WriteAllText(tmp, content, new System.Text.UTF8Encoding(false));
        if (File.Exists(path))
            File.Replace(tmp, path, null, ignoreMetadataErrors: true);
        else
            File.Move(tmp, path);
        return backup;
    }

    [RelayCommand] private void ValidateConfig()
    {
        try { JsonDocument.Parse(ConfigJson); ConfigStatus = "JSON válido."; }
        catch (Exception ex) { ConfigStatus = ex.Message; }
    }
}
