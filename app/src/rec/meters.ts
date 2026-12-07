import type { MeterInfo } from './types';

// The profile table of the firmware (src/meter_profiles.cpp) as the `meters` command reports it.
// Only the simulated device uses this copy. A real device is asked, so the app never goes out of date.
export const FIRMWARE_METERS: MeterInfo[] = [
  { key: 'pzem', name: 'PZEM-004T v3', addr: 248, baud: 9600, par: 0 },
  { key: 'sdm120', name: 'Eastron SDM120', addr: 1, baud: 2400, par: 0 },
  { key: 'sdm630', name: 'Eastron SDM630', addr: 1, baud: 9600, par: 0 },
  { key: 'em210', name: 'Carlo Gavazzi EM210', addr: 1, baud: 9600, par: 0 },
  { key: 'em340', name: 'Carlo Gavazzi EM330/EM340', addr: 1, baud: 9600, par: 0 },
  { key: 'dmed330', name: 'Lovato DMED330', addr: 1, baud: 9600, par: 0 },
  { key: 'pac1600', name: 'Siemens 7KT PAC1600', addr: 1, baud: 9600, par: 0 },
  { key: 'b23', name: 'ABB B23/B24', addr: 1, baud: 9600, par: 0 },
  { key: 'dtsu666', name: 'Chint DTSU666', addr: 1, baud: 9600, par: 0 },
  { key: 'pac3x00', name: 'Siemens PAC3120/3200/4200', addr: 126, baud: 19200, par: 3 },
  { key: 'iem3x50', name: 'Schneider iEM3150-3355', addr: 1, baud: 19200, par: 1 },
];
