using System.Windows;
using Microsoft.Extensions.DependencyInjection;
using UmbraManager.Services;
using UmbraManager.ViewModels;
using UmbraManager.Views;

namespace UmbraManager;

public partial class App : Application
{
    private void Application_Startup(object sender, StartupEventArgs e)
    {
        DispatcherUnhandledException += (_, args) =>
        {
            MessageBox.Show(args.Exception.Message, "UmbraManager — Erro", MessageBoxButton.OK, MessageBoxImage.Error);
            args.Handled = true;
        };

        ShutdownMode = ShutdownMode.OnExplicitShutdown;

        // Antes de criar qualquer TextBox: "0." não some mais e vírgula vale como decimal.
        Helpers.DecimalTextInput.Install();

        // Ferramenta de desenvolvimento: UmbraManager.exe --snapshots <pasta> [LxA] (sem login, sem rede).
        if (e.Args.Length >= 2 && e.Args[0] == "--snapshots")
        {
            var width = 1366;
            var height = 768;
            if (e.Args.Length >= 3)
            {
                var parts = e.Args[2].Split('x');
                if (parts.Length == 2 && int.TryParse(parts[0], out var w) && int.TryParse(parts[1], out var h))
                {
                    width = w;
                    height = h;
                }
            }
            Helpers.SnapshotRunner.Run(this, e.Args[1], width, height);
            return;
        }

        ServiceProvider? provider = null;
        MainViewModel? vm = null;
        try
        {
            AppConfig.Instance.Load();
            provider = AppServices.Build();

            var login = new LoginDialog();
            if (login.ShowDialog() != true
                || string.IsNullOrWhiteSpace(login.Username)
                || string.IsNullOrWhiteSpace(login.Token)
                || string.IsNullOrWhiteSpace(login.Role))
            {
                provider.Dispose();
                Shutdown();
                return;
            }

            AppConfig.Instance.AdminUsername = login.Username;
            AppConfig.Instance.AdminToken = login.Token;
            AppConfig.Instance.AdminRole = login.Role;

            var php = provider.GetRequiredService<PhpAdminClient>();
            php.Configure(AppConfig.Instance.PhpApiBase, AppConfig.Instance.AdminUsername, AppConfig.Instance.AdminToken);

            vm = provider.GetRequiredService<MainViewModel>();
            vm.ApplyAdminRoleVisibility(AppConfig.Instance.AdminRole);
            var vmForRefresh = vm;
            php.TokenRefresher = () => RequestFreshTokenAsync(vmForRefresh);

            var main = new MainWindow { DataContext = vm };
            MainWindow = main;
            var capturedProvider = provider;
            var capturedVm = vm;
            main.Closed += (_, _) =>
            {
                try { capturedVm.Dispose(); } catch { /* ignore */ }
                try { capturedProvider.Dispose(); } catch { /* ignore */ }
                Shutdown();
            };
            main.Show();
            // Só inicia polls/HTTP depois da janela aberta com sucesso.
            capturedVm.StartRuntime();
            provider = null;
            vm = null;
        }
        catch (Exception ex)
        {
            try { vm?.Dispose(); } catch { /* ignore */ }
            try { provider?.Dispose(); } catch { /* ignore */ }
            MessageBox.Show(
                $"Não foi possível abrir o painel:\n\n{ex.Message}" +
                (ex.InnerException != null ? $"\n\nDetalhe: {ex.InnerException.Message}" : "") +
                (ex is System.Windows.Markup.XamlParseException xpe && xpe.LineNumber > 0
                    ? $"\n\nXAML linha {xpe.LineNumber}, posição {xpe.LinePosition}"
                    : ""),
                "UmbraManager — Erro",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
            Shutdown();
        }
    }

    /// <summary>
    /// Token do Manager venceu (401): pede a senha do mesmo operador e devolve o token novo.
    /// O papel pode ter mudado no banco; as abas visíveis seguem o papel novo.
    /// </summary>
    private Task<string?> RequestFreshTokenAsync(MainViewModel vm)
    {
        return Dispatcher.InvokeAsync(() =>
        {
            var user = AppConfig.Instance.AdminUsername;
            var dlg = new LoginDialog { Title = "Sessão expirada: entre de novo" };
            if (MainWindow is { IsVisible: true } owner)
                dlg.Owner = owner;
            dlg.UsernameBox.Text = user;
            dlg.UsernameBox.IsEnabled = false;
            dlg.ErrorText.Text = "A sessão do painel expirou (12 h). Digite a senha para continuar.";
            dlg.Loaded += (_, _) => dlg.PasswordBox.Focus();
            if (dlg.ShowDialog() != true || string.IsNullOrWhiteSpace(dlg.Token))
                return (string?)null;
            AppConfig.Instance.AdminToken = dlg.Token;
            if (!string.IsNullOrWhiteSpace(dlg.Role) && dlg.Role != AppConfig.Instance.AdminRole)
                vm.ApplyAdminRoleVisibility(dlg.Role);
            return dlg.Token;
        }).Task;
    }
}
