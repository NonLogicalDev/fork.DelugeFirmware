import test from 'node:test';
import assert from 'node:assert/strict';
import { movedPosition } from '../src/module-movement.js';

const widthOf = type => ({ long: 4, short: 2 })[type];
const target = { id: 1, type: 'long', pos: 34 };
const blocker = { id: 2, type: 'short', pos: 39 };

test('moves horizontally and vertically without changing the input objects', () => {
  assert.equal(movedPosition([target, blocker], target, -1, 0, widthOf), 33);
  assert.equal(movedPosition([target, blocker], target, 0, 1, widthOf), 50);
  assert.equal(target.pos, 34);
});
test('rejects collisions, row wrap, and crossing the grid boundary', () => {
  assert.equal(movedPosition([target, blocker], target, 2, 0, widthOf), null);
  assert.equal(movedPosition([{ ...target, pos: 28 }], { ...target, pos: 28 }, 1, 0, widthOf), null);
  assert.equal(movedPosition([{ ...target, pos: 2 }], { ...target, pos: 2 }, 0, -1, widthOf), null);
  assert.equal(movedPosition([{ ...target, pos: 114 }], { ...target, pos: 114 }, 0, 1, widthOf), null);
});
