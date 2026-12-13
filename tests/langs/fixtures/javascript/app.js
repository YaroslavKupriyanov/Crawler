import { readFile } from "fs/promises";

export class Loader {
  constructor(path) {
    this.path = path;
  }

  async load() {
    const text = `template ${this.path} {`;
    return readFile(text);
  }

  static create(path) {
    return new Loader(path);
  }

  get size() {
    return 1;
  }

  get() {
    return this.path;
  }
}

export function parse(text) {
  for (const line of text) {
    if (line) {
      console.log(line);
    }
  }
}

function* ids() {
  yield 1;
}

export const handler = async (event) => {
  return event;
};

const add = (a, b) => {
  return a + b;
};

async function main() {
  for await (const chunk of stream) {
    console.log(chunk);
  }
}
