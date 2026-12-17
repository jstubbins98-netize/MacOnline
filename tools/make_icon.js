// Generates the ICN# (icon + mask) hex used in MacOnline.r.
// Usage: node tools/make_icon.js
// # = ink, o = white, . = transparent (including gaps inside the cord).
const art = [
  "................................",
  "...........#######..............",
  ".........###oo#oo###............",
  ".......##o#ooo#ooo#o##..........",
  "......#ooo#ooo#ooo#ooo#.........",
  ".....#ooo#oooo#oooo#ooo#........",
  "....#oooo###########oooo#.......",
  "....#o####oooo#oooo####o######..",
  "...###oo#ooooo#ooooo#oo###....#.",
  "...#oooo#ooooo#ooooo#ooo#o#....#",
  "..#ooooo#ooooo#ooooo#oo#oo#....#",
  "..#ooooo#ooooo#ooooooo#ooo#....#",
  "..#ooooo#ooooo#ooooo##oooo#....#",
  ".###############ooo#ooo####....#",
  "#.#ooooo#oooooooo##ooooooo#...#.",
  "#.#ooooo#oooooo##ooo#ooooo#..#..",
  "#.#ooooo#oooo##ooooo#ooooo###...",
  "#..#ooooooo##ooooooo#ooo#o##....",
  ".#.ooooo###ooo#ooooo##########..",
  "..######oooooo#ooooo#ooooooooo#.",
  "....#oooo##########o#o#######o##",
  ".....#ooo#oooo#ooooo#o#ooooo#o##",
  "......#ooo#ooo#ooo#o#o#######o##",
  ".......##o#ooo#ooo#o#ooooooooo##",
  ".........###oo#oo####ooooooooo##",
  "...........#######..#ooooooooo##",
  "....................#ooooooooo##",
  "....................#ooooooooo##",
  "....................#ooooooooo##",
  "....................#ooooooooo##",
  ".....................##########.",
  "......................########..",
];
if (art.length !== 32 || art.some(row => !/^[#.o]{32}$/.test(row))) {
  throw new Error("Expected a 32 x 32 monochrome icon");
}
const grid = art.map(row => [...row].map(pixel => pixel === "#"));
const mask = art.map(row => [...row].map(pixel => pixel !== "."));
const hex = (g) => g.map((r) => {
  let v = 0n; r.forEach((on, i) => { if (on) v |= 1n << BigInt(31 - i); });
  return v.toString(16).toUpperCase().padStart(8, "0");
});
const fmt = (rows) => { const out = []; for (let i = 0; i < 32; i += 4) out.push('\t\t$"' + rows.slice(i, i + 4).join(" ") + '"'); return out.join("\n"); };
console.log("resource 'ICN#' (128) {\n\t{\n" + fmt(hex(grid)) + ",\n\n" + fmt(hex(mask)) + "\n\t}\n};");
