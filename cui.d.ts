// Generated from the ZX01 image descriptor table.
export interface Surface {
  readonly cuiSurface: "CuiSurface";
}

export type Element = unknown;

export declare function lineChart(
  arg0: Surface,
  arg1: string,
  arg2: string,
  arg3: number[],
  arg4: number
): void;

export declare function dialog(
  arg0: Surface,
  arg1: string,
  arg2: boolean,
  arg3: () => boolean | void
): boolean;

export declare function slider(
  arg0: Surface,
  arg1: string,
  arg2: string,
  arg3: number,
  arg4: number,
  arg5: number
): number;

export declare function textarea(
  arg0: Surface,
  arg1: string,
  arg2: string,
  arg3: string,
  arg4?: number
): string;

export declare function input(
  arg0: Surface,
  arg1: string,
  arg2: string,
  arg3: string
): string;

export declare function button(arg0: Surface, arg1: string, arg2: string): boolean;

export declare function text(arg0: Surface, arg1: string): void;

export declare function heading(arg0: Surface, arg1: string): void;

export declare function row(
  arg0: Surface,
  arg1: number,
  arg2: number,
  arg3: () => void
): void;

export declare function column(
  arg0: Surface,
  arg1: number,
  arg2: number,
  arg3: () => void
): void;

export declare function view(
  arg0: Surface,
  arg1: () => void,
  arg2?: () => boolean
): unknown;

export declare function create(arg0: string): Surface;
