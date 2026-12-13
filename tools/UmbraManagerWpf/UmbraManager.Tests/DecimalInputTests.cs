using System.Globalization;
using System.Text.Json;
using UmbraManager.Services;
using Xunit;

namespace UmbraManager.Tests;

/// <summary>
/// Leitura de números e respostas admin independente da cultura do Windows (pt-BR usa vírgula):
/// antes, "0.2500" vindo do PHP virava 2500 e "100.5" no GM Console virava 1005.
/// </summary>
public class DecimalInputTests
{
    [Theory]
    [InlineData("0.2500", 0.25)]
    [InlineData("0,25", 0.25)]
    [InlineData("100.5", 100.5)]
    [InlineData("-3.75", -3.75)]
    [InlineData("1.234,5", 1234.5)]
    [InlineData("1,234.5", 1234.5)]
    [InlineData("  42 ", 42)]
    [InlineData("1e3", 1000)]
    public void TryParse_AcceptsDotAndComma(string raw, double expected)
    {
        Assert.True(DecimalInput.TryParse(raw, out var v));
        Assert.Equal(expected, v, 6);
    }

    [Theory]
    [InlineData("")]
    [InlineData(null)]
    [InlineData("abc")]
    public void TryParse_RejectsInvalid(string? raw)
    {
        Assert.False(DecimalInput.TryParse(raw, out _));
    }

    [Fact]
    public void TryParse_DoesNotDependOnCurrentCulture()
    {
        var saved = CultureInfo.CurrentCulture;
        try
        {
            CultureInfo.CurrentCulture = new CultureInfo("pt-BR");
            Assert.True(DecimalInput.TryParse("0.2500", out var v));
            Assert.Equal(0.25, v, 6);
        }
        finally
        {
            CultureInfo.CurrentCulture = saved;
        }
    }

    [Fact]
    public void GmParser_ReadsDecimalArgsInPtBr()
    {
        var saved = CultureInfo.CurrentCulture;
        try
        {
            CultureInfo.CurrentCulture = new CultureInfo("pt-BR");
            var (cmd, args) = GmCommandLineParser.Parse("teleport player_id=7 x=100.5 y=-20,25 z=3");
            Assert.Equal("teleport", cmd);
            Assert.Equal(7, args["player_id"]!.GetValue<int>());
            Assert.Equal(100.5, args["x"]!.GetValue<double>(), 6);
            Assert.Equal(-20.25, args["y"]!.GetValue<double>(), 6);
            Assert.Equal(3, args["z"]!.GetValue<int>());
        }
        finally
        {
            CultureInfo.CurrentCulture = saved;
        }
    }

    [Theory]
    [InlineData("""{"success":true,"data":{"ok":true}}""", true)]
    [InlineData("""{"success":true,"data":{"reloaded":true}}""", true)]
    [InlineData("""{"success":true}""", true)]
    [InlineData("""{"success":false,"error":"unknown command: x"}""", false)]
    [InlineData("""{"success":true,"data":{"ok":false,"message":"LootService indisponível"}}""", false)]
    [InlineData("""{"success":true,"data":{"error":"message vazio"}}""", false)]
    public void InterpretResponse_ReadsAdminServerShape(string json, bool expectedOk)
    {
        using var doc = JsonDocument.Parse(json);
        var (ok, msg) = AdminChannelHub.InterpretResponse(doc.RootElement);
        Assert.Equal(expectedOk, ok);
        if (!expectedOk) Assert.False(string.IsNullOrWhiteSpace(msg));
    }
}
