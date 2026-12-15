.pragma library

// 从 start（焦点链上的第一步）出发再沿焦点链前进 extraSteps 步，只对最终项设置焦点。
// 链到头时停在最后一个有效项；start 为空时返回 null。
function focusStep(start, extraSteps, forward) {
    if (!start)
        return null;
    let it = start;
    for (let i = 0; i < extraSteps; ++i) {
        const next = it.nextItemInFocusChain(forward);
        if (!next)
            break;
        it = next;
    }
    it.forceActiveFocus(Qt.TabFocusReason);
    return it;
}
