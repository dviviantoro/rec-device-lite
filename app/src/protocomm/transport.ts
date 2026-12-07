/** One request/response exchange with a protocomm endpoint. */
export interface Transport {
  request(endpoint: string, data: Uint8Array): Promise<Uint8Array>;
  close(): void;
}
