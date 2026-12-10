<?php
/**
 * POST /api/character/update_position.php — DESATIVADO (auditoria 2026-12-09, A4).
 *
 * Gravava pos_x/pos_y/pos_z e current_zone enviados pelo cliente: qualquer cliente modificado se
 * teleportava (e trocava de mapa) no próximo login. A posição agora é só da zone:
 * - autosave periódico (ZoneServer, UPDATE players SET pos_x...);
 * - saída/troca de canal (ChannelTransferService::runtimeStateSteps).
 * Responde sucesso sem gravar para o cliente atual (SavePlayerPosition) não registrar erro.
 */
header('Content-Type: application/json; charset=utf-8');
require_once __DIR__ . '/../../helpers/cors_helper.php';
umbra_send_cors();
header('Access-Control-Allow-Methods: POST');
header('Access-Control-Allow-Headers: Content-Type, Authorization');

echo json_encode([
    'success' => true,
    'saved' => false,
    'message' => 'A posição é gravada pelo servidor do jogo.',
], JSON_UNESCAPED_UNICODE);
