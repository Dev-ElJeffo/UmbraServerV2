using System.Collections.ObjectModel;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using UmbraManager.Models;
using UmbraManager.Services;
using UmbraManager.Views;

namespace UmbraManager.ViewModels;

/// <summary>Mail do sistema: histórico e envio com anexos (um player ou todos).</summary>
public partial class MainViewModel
{
    public ObservableCollection<MailAdminRow> MailAdminRows { get; } = new();
    [ObservableProperty] private int _mailToPlayerId;
    [ObservableProperty] private string _mailSubject = "";
    [ObservableProperty] private string _mailBody = "";
    [ObservableProperty] private bool _mailSendToAll;
    [ObservableProperty] private string _mailListFilterSubject = "";
    [ObservableProperty] private int _mailListFilterPlayerId;

    [RelayCommand]
    private async Task RefreshMailAdminAsync()
    {
        await EnsureItemsLoadedAsync(); // seletor de item dos anexos
        MailAdminRows.Clear();
        var (ok, err, doc) = await Php.ListMailAdminAsync(MailListFilterPlayerId, MailListFilterSubject);
        if (!ok || doc == null)
        {
            StatusText = $"Mail: {err}";
            return;
        }
        try
        {
            if (doc.RootElement.TryGetProperty("mails", out var arr))
            {
                foreach (var m in arr.EnumerateArray())
                {
                    MailAdminRows.Add(new MailAdminRow
                    {
                        MailId = TryGetIntProp(m, "mail_id"),
                        RecipientPlayerId = TryGetIntProp(m, "recipient_player_id"),
                        ToName = m.TryGetProperty("to_name", out var tn) ? tn.GetString() ?? "" : "",
                        FromName = m.TryGetProperty("from_name", out var fn) ? fn.GetString() ?? "" : "",
                        Subject = m.TryGetProperty("subject", out var s) ? s.GetString() ?? "" : "",
                        AttachmentCount = TryGetIntProp(m, "attachment_count"),
                        IsRead = TryGetBoolProp(m, "is_read"),
                        CreatedAt = m.TryGetProperty("created_at", out var c) ? c.GetString() ?? "" : "",
                    });
                }
            }
            StatusText = $"Mail: {MailAdminRows.Count}";
        }
        finally { doc.Dispose(); }
    }

    private object[] BuildMailAttachmentsPayload()
    {
        var list = new List<object>();
        foreach (var slot in MailAttachSlots)
        {
            var p = slot.ToPayload();
            if (p != null) list.Add(p);
        }
        return list.ToArray();
    }

    [RelayCommand]
    private async Task AdminSendMailAsync()
    {
        if (string.IsNullOrWhiteSpace(MailSubject) || string.IsNullOrWhiteSpace(MailBody))
        {
            MessageBox.Show("Assunto e corpo obrigatórios.", "Mail");
            return;
        }
        var atts = BuildMailAttachmentsPayload();
        if (MailSendToAll)
        {
            if (MessageBox.Show(
                    $"Enviar carta a TODOS os players com {atts.Length} anexo(s)?",
                    "Confirmar envio em massa",
                    MessageBoxButton.YesNo) != MessageBoxResult.Yes)
                return;
            var (ok, err, doc) = await Php.AdminSendMailAllAsync(MailSubject, MailBody, atts);
            if (!ok) { MessageBox.Show(err, "Mail all"); return; }
            var sent = 0;
            if (doc != null)
            {
                sent = TryGetIntProp(doc.RootElement, "sent");
                doc.Dispose();
            }
            Audit.Log(AppConfig.Instance.AdminUsername, "admin_send_mail_all", $"sent={sent};atts={atts.Length}");
            foreach (var z in GetAuthenticatedZoneServices())
                await AdminHub.SendCommandAsync(z, "flush_mail_notify_queue");
            StatusText = $"Mail enviado a {sent} players.";
        }
        else
        {
            if (MailToPlayerId <= 0)
            {
                MessageBox.Show("Informe o ID do player destinatário.", "Mail");
                return;
            }
            // Anexo cria item do nada: confirma antes, como no envio em massa.
            if (atts.Length > 0 &&
                MessageBox.Show($"Enviar carta ao player #{MailToPlayerId} com {atts.Length} anexo(s)?",
                    "Confirmar envio", MessageBoxButton.YesNo) != MessageBoxResult.Yes)
                return;
            var (ok, err, doc) = await Php.AdminSendMailAsync(MailToPlayerId, MailSubject, MailBody, atts);
            if (!ok) { MessageBox.Show(err, "Mail"); return; }
            long mailId = 0;
            if (doc != null)
            {
                mailId = TryGetIntProp(doc.RootElement, "mail_id");
                doc.Dispose();
            }
            Audit.Log(AppConfig.Instance.AdminUsername, "admin_send_mail",
                $"to={MailToPlayerId};mail={mailId};atts={atts.Length}");
            var args = new JsonObject
            {
                ["player_id"] = MailToPlayerId,
                ["mail_id"] = mailId,
                ["from_name"] = "Sistema",
                ["subject"] = MailSubject,
            };
            foreach (var z in GetAuthenticatedZoneServices())
                await AdminHub.SendCommandAsync(z, "notify_mail", args);
            StatusText = $"Mail #{mailId} enviado ao player {MailToPlayerId}.";
        }
        ClearMailFormAfterSend();
        await RefreshMailAdminAsync();
    }

    /// <summary>
    /// Depois de enviar, limpa assunto, corpo e anexos: antes o form ficava preenchido e um segundo
    /// clique reenviava os mesmos itens (duplicação de item pelo Manager).
    /// </summary>
    private void ClearMailFormAfterSend()
    {
        MailSubject = "";
        MailBody = "";
        foreach (var slot in MailAttachSlots)
        {
            slot.ItemTemplateId = 0;
            slot.Quantity = 1;
            slot.RefinementLevel = 0;
            slot.Durability = 100f;
        }
    }
}
