# audit_widget_padding.py — levantamento (só leitura) do padding das janelas UMG.
#
# Uso no editor (Output Log > Python, ou Tools > Execute Python Script):
#   exec(open(r'D:\UmbraServerV2\tools\ue\audit_widget_padding.py', encoding='utf-8').read())
#   audit()                                   # todas as janelas em /Game/Widgets, 3 níveis
#   audit(only=['WBP_FriendList'], depth=4)   # só algumas, mais fundo
#
# Padrão (GUIA_DESIGN_SYSTEM_UE561 §Padding): Border_Window 0, title bar encostada nas bordas,
# seções com slot 10/8/10/4. Janelas com Border_Window > 8 e Border_TitleBar aparecem com [!].
# Não altera nenhum asset.

import unreal


def _m(x):
    return '%g,%g,%g,%g' % (x.left, x.top, x.right, x.bottom)


def _slot_pad(w):
    s = w.slot
    if s is None:
        return ''
    try:
        return _m(s.get_editor_property('padding'))
    except Exception:
        return ''


def _children(w):
    if isinstance(w, unreal.ContentWidget):
        c = w.get_content()
        return [c] if c else []
    if isinstance(w, unreal.PanelWidget):
        return list(w.get_all_children())
    return []


def _describe(w, depth, max_depth, out, parent_is_border):
    info = w.get_name() + ' <' + w.get_class().get_name() + '>'
    sp = _slot_pad(w)
    # O slot do filho de um Border espelha o padding do Border: não repetir.
    if sp and sp != '0,0,0,0' and not parent_is_border:
        info += ' slot=' + sp
    is_border = isinstance(w, unreal.Border)
    if is_border:
        info += ' pad=' + _m(w.get_editor_property('padding'))
    out.append('  ' * depth + info)
    if depth < max_depth:
        for k in _children(w):
            _describe(k, depth + 1, max_depth, out, is_border)


def audit(root='/Game/Widgets', depth=2, only=None, show=True):
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    lines = []
    flagged = []
    for a in ar.get_assets_by_path(root, recursive=True):
        if str(a.asset_class_path.asset_name) != 'WidgetBlueprint':
            continue
        pkg = str(a.package_name)
        name = str(a.asset_name)
        if only and name not in only:
            continue
        base = pkg + '.' + name + ':WidgetTree.'
        win = unreal.find_object(None, base + 'Border_Window')
        if not win:
            unreal.load_asset(pkg)
            win = unreal.find_object(None, base + 'Border_Window')
        if not win:
            continue
        pad = win.get_editor_property('padding')
        has_title = unreal.find_object(None, base + 'Border_TitleBar') is not None
        bad = has_title and max(pad.left, pad.top, pad.right, pad.bottom) > 8
        if bad:
            flagged.append(name)
        out = []
        _describe(win, 0, depth, out, False)
        lines.append(('[!] ' if bad else '') + pkg + '\n' + '\n'.join(out))
    lines.append('janelas fora do padrão: %d %s' % (len(flagged), ', '.join(flagged)))
    text = '\n'.join(lines)
    if show:
        print(text)
    return text
