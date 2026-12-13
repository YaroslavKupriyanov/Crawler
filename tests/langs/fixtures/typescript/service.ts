import { Request } from "./types";

export interface Options {
  retries: number;
}

export type Result = {
  ok: boolean;
};

export enum State {
  Idle,
  Busy,
}

export class Service {
  private readonly name: string;

  constructor(name: string) {
    this.name = name;
  }

  public async handle(request: Request): Promise<Result> {
    return { ok: true };
  }

  private log(message: string): void {
    console.log(message);
  }
}

export function create(name: string): Service {
  return new Service(name);
}

export const retry = async <T>(task: () => Promise<T>): Promise<T> => {
  return task();
};
