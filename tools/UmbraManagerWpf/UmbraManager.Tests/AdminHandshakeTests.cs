using UmbraManager.Services;
using Xunit;

namespace UmbraManager.Tests;

/// <summary>
/// Handshake do admin TCP: o Manager e o AdminServer (C++) precisam assinar exatamente a mesma mensagem.
/// Com desafio do servidor (hello/challenge) a mensagem é "server_nonce:nonce"; no legado, só o nonce.
/// O HMAC sai em hex minúsculo, como o hmacSha256Hex do src/admin/AdminCrypto.cpp.
/// </summary>
public class AdminHandshakeTests
{
    [Fact]
    public void Hmac_MatchesRfc4231TestCase2()
    {
        // RFC 4231, caso 2: key "Jefe", data "what do ya want for nothing?".
        var hex = AdminClient.ComputeHmacHex("Jefe", "what do ya want for nothing?");
        Assert.Equal("5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843", hex);
    }

    [Fact]
    public void Hmac_IsLowercaseHex64()
    {
        var hex = AdminClient.ComputeHmacHex("segredo", "abc");
        Assert.Equal(64, hex.Length);
        Assert.Matches("^[0-9a-f]{64}$", hex);
    }

    [Fact]
    public void Message_WithServerNonce_IsServerColonClient()
    {
        Assert.Equal("aa11:bb22", AdminClient.BuildHandshakeMessage("aa11", "bb22"));
    }

    [Theory]
    [InlineData(null)]
    [InlineData("")]
    public void Message_Legacy_IsClientNonceOnly(string? serverNonce)
    {
        Assert.Equal("bb22", AdminClient.BuildHandshakeMessage(serverNonce, "bb22"));
    }

    [Fact]
    public void Hmac_DiffersWhenServerNonceChanges()
    {
        // Mesmo nonce do cliente com desafios diferentes não pode gerar a mesma assinatura (anti-replay).
        var a = AdminClient.ComputeHmacHex("k", AdminClient.BuildHandshakeMessage("n1", "c"));
        var b = AdminClient.ComputeHmacHex("k", AdminClient.BuildHandshakeMessage("n2", "c"));
        Assert.NotEqual(a, b);
    }
}
