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

/// <summary>Agendador: ações rápidas e tarefas recorrentes.</summary>
public partial class MainViewModel
{
    // ============== Scheduler: ações rápidas ==============

    [ObservableProperty] private string _newTaskDescription = "";
    [ObservableProperty] private string _newTaskAction = "broadcast_zones";
    [ObservableProperty] private string _newTaskTarget = "";
    [ObservableProperty] private int _newTaskIntervalMinutes = 30;

    public IReadOnlyList<string> TaskActionTypes { get; } = new[]
    {
        "restart_stack", "restart_service", "broadcast_zones", "save_positions",
        "reload_config", "custom_command"
    };

    [RelayCommand] private void ScheduleRestartAll() =>
        AddSchedulerTask("restart_all", "Restart stack", 360, "restart_stack", "");

    [RelayCommand] private void ScheduleSavePositions() =>
        AddSchedulerTask("save_positions", "Save player positions (force)", 15, "save_positions", "");

    [RelayCommand] private void ScheduleReloadConfig() =>
        AddSchedulerTask("reload_config", "Reload config in all services", 60, "reload_config", "");

    [RelayCommand] private void ScheduleHourlyBroadcast() =>
        AddSchedulerTask("broadcast", "Broadcast '[ServerInfo] Online' a todas zonas", 30,
            "broadcast_zones", "[ServerInfo] Servidor online — boas aventuras!");

    [RelayCommand] private void ScheduleStatsLog() =>
        AddSchedulerTask("stats_log", "Logar stats no auditoria", 5, "custom_command", "");

    [RelayCommand] private void AddCustomTask()
    {
        if (string.IsNullOrWhiteSpace(NewTaskDescription))
        {
            MessageBox.Show("Informe uma descrição para a tarefa.", "Validação");
            return;
        }
        if (NewTaskIntervalMinutes <= 0)
        {
            MessageBox.Show("Intervalo deve ser maior que zero (em minutos).", "Validação");
            return;
        }
        AddSchedulerTask(NewTaskAction, NewTaskDescription, NewTaskIntervalMinutes, NewTaskAction, NewTaskTarget);
        NewTaskDescription = "";
        NewTaskTarget = "";
    }

    private void AddSchedulerTask(string baseId, string description, int minutes,
                                  string action, string target)
    {
        var runner = BuildSchedulerRunner(action, target);
        var id = Scheduler.AddTask(baseId, description, minutes, action, target, runner);
        var item = new ScheduledTaskItem
        {
            Id = id,
            Description = description,
            Action = action,
            Target = target,
            IntervalMinutes = minutes,
            NextRun = Scheduler.GetNextRun(id) ?? DateTime.UtcNow.AddMinutes(minutes),
            Enabled = true
        };
        ScheduledTasks.Add(item);
        StatusText = $"Tarefa '{id}' agendada (a cada {minutes} min).";
    }

    [RelayCommand] private async Task RunTaskNow(ScheduledTaskItem? task)
    {
        if (task == null) return;
        await Scheduler.RunNowAsync(task.Id);
    }

    [RelayCommand] private void ToggleTask(ScheduledTaskItem? task)
    {
        if (task == null) return;
        task.Enabled = !task.Enabled;
        Scheduler.SetEnabled(task.Id, task.Enabled);
        StatusText = $"Tarefa '{task.Id}' {(task.Enabled ? "ativada" : "pausada")}.";
    }

    [RelayCommand] private void RemoveTask(ScheduledTaskItem? task)
    {
        if (task == null) return;
        var r = MessageBox.Show($"Remover tarefa '{task.Id}'?", "Confirmar",
            MessageBoxButton.YesNo, MessageBoxImage.Question);
        if (r != MessageBoxResult.Yes) return;
        Scheduler.RemoveTask(task.Id);
        ScheduledTasks.Remove(task);
    }
}
