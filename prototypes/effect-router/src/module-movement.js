// A module occupies one contiguous row. Reject moves that would wrap, overlap,
// or leave the grid; the caller can then leave both its position and history unchanged.
export function movedPosition(modules, target, dx, dy, widthOf) {
  const width = widthOf(target.type);
  const column = target.pos % 16 + dx;
  const row = Math.floor(target.pos / 16) + dy;
  if (row < 0 || row >= 8 || column < 0 || column + width > 16) return null;
  const start = row * 16 + column;
  for (const module of modules) {
    if (module.id === target.id || Math.floor(module.pos / 16) !== row) continue;
    if (start < module.pos + widthOf(module.type) && module.pos < start + width) return null;
  }
  return start;
}
