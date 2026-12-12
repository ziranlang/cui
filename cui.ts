import { native } from "ziran";
import type { Element } from "ziran";

export interface Surface {
  readonly cuiSurface: "CuiSurface";
}

export const create: (id: string) => Surface = native("cui.create");
export const view: (
  surface: Surface,
  draw: () => void,
  dark?: () => boolean
) => Element = native("cui.view");
export const column: (
  surface: Surface,
  pad: number,
  gap: number,
  draw: () => void
) => void = native("cui.column");
export const row: (
  surface: Surface,
  pad: number,
  gap: number,
  draw: () => void
) => void = native("cui.row");
export const heading: (surface: Surface, text: string) => void = native("cui.heading");
export const text: (surface: Surface, text: string) => void = native("cui.text");
export const button: (surface: Surface, id: string, label: string) => boolean =
  native("cui.button");
export const input: (
  surface: Surface,
  id: string,
  placeholder: string,
  value: string
) => string = native("cui.input");
export const textarea: (
  surface: Surface,
  id: string,
  placeholder: string,
  value: string,
  height?: number
) => string = native("cui.textarea");
export const slider: (
  surface: Surface,
  id: string,
  label: string,
  value: number,
  min: number,
  max: number
) => number = native("cui.slider");
export const dialog: (
  surface: Surface,
  title: string,
  open: boolean,
  draw: () => boolean | void
) => boolean = native("cui.dialog");
export const lineChart: (
  surface: Surface,
  id: string,
  series: string,
  values: number[],
  height: number
) => void = native("cui.lineChart");
