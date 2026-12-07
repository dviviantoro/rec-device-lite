export interface MeterInfo { key: string; name: string; addr: number; baud: number; par: number }
export interface WifiNet { ssid: string; rssi: number; enc: number }

export interface DeviceConfig {
  ssid: string;
  psk?: string;
  key: string;
  url: string;
  site?: string;
  pin?: string;
  limit_w?: number;
  tz_s?: number;
  interval_s?: number;
  lang?: 'en' | 'id';
  ts?: number;
  meter?: string;
  maddr?: number;
  mbaud?: number;
  mpar?: number;
}

export type DeviceState = 'idle' | 'joining' | 'wifi_fail' | 'key_fail' | 'online';
export interface DeviceStatus {
  state: DeviceState;
  step: number;          // joining: 0 Wi-Fi, 1 IP, 2 reach server, 3 check key. online: 4
  err: string;
  code: string;
  http: number;
  ip: string;
  rssi: number;
}

export interface HelloReply { ok: boolean; name: string; fw: string; v: number }

/** What the pairing page shows for the PAR "Serial format" choice (matches the firmware's mpar). */
export const PARITY_LABELS = ['8N1 (no parity, 1 stop bit)', '8E1 (even parity)', '8O1 (odd parity)', '8N2 (no parity, 2 stop bits)'];
export const BAUDS = [1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200];
