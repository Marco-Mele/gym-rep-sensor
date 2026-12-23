"""Riceve i dati grezzi dal sensore via Bluetooth e li salva in CSV.

    pip install bleak
    python strumenti/ricevi_ble.py --secondi 10 --file prova.csv
"""
import argparse
import asyncio
import csv
import struct

BASE = '7a1e%04x-5b0c-4f7e-9d3a-2c6b8e4f1a90'
SERVIZIO, DATI, COMANDI, STATO = (BASE % i for i in range(1, 5))
G_PER_LSB = 0.244e-3
DPS_PER_LSB = 35e-3


def decodifica(pacchetto):
    """Restituisce (sequenza, t_ms del primo campione, [(ax, ay, az, gx, gy, gz), ...])."""
    sequenza, n, _, t_ms = struct.unpack_from('<HBBI', pacchetto)
    if len(pacchetto) != 8 + 12 * n:
        raise ValueError('lunghezza del pacchetto non valida')
    campioni = []
    for i in range(n):
        gx, gy, gz, ax, ay, az = struct.unpack_from('<6h', pacchetto, 8 + 12 * i)
        campioni.append((ax * G_PER_LSB, ay * G_PER_LSB, az * G_PER_LSB,
                         gx * DPS_PER_LSB, gy * DPS_PER_LSB, gz * DPS_PER_LSB))
    return sequenza, t_ms, campioni


def con_tempi(pacchetti):
    """Assegna un tempo a ogni campione, interpolando tra gli inizi dei pacchetti."""
    righe = []
    passo = 1000 / 104
    for i, (seq, t, campioni) in enumerate(pacchetti):
        if i + 1 < len(pacchetti) and (pacchetti[i + 1][0] - seq) & 0xFFFF == 1:
            passo = (pacchetti[i + 1][1] - t) / len(campioni)
        righe += [(t + k * passo, *c) for k, c in enumerate(campioni)]
    return righe


def persi(pacchetti):
    return sum(((b[0] - a[0]) & 0xFFFF) - 1 for a, b in zip(pacchetti, pacchetti[1:]))


def stato(dati):
    chiavi = ('versione', 'attivo', 'errore', 'usb', 'batteria_mv')
    return dict(zip(chiavi, struct.unpack('<4BH', dati)))


async def registra(secondi):
    from bleak import BleakClient, BleakScanner
    dispositivo = await BleakScanner.find_device_by_filter(
        lambda d, adv: SERVIZIO in adv.service_uuids, timeout=15)
    if dispositivo is None:
        raise SystemExit('Sensore non trovato: e\' acceso e non gia\' collegato ad altro?')
    pacchetti = []
    async with BleakClient(dispositivo) as c:
        print('Collegato, MTU', c.mtu_size, stato(await c.read_gatt_char(STATO)))
        await c.start_notify(DATI, lambda _, d: pacchetti.append(decodifica(d)))
        await c.write_gatt_char(COMANDI, b'\x01', response=True)
        await asyncio.sleep(secondi)
        print(stato(await c.read_gatt_char(STATO)))
        await c.write_gatt_char(COMANDI, b'\x00', response=True)
        await asyncio.sleep(0.5)
        print(stato(await c.read_gatt_char(STATO)))
    return pacchetti


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--secondi', type=float, default=10)
    p.add_argument('--file', default='registrazione.csv')
    a = p.parse_args()
    pacchetti = asyncio.run(registra(a.secondi))
    righe = con_tempi(pacchetti)
    if len(righe) < 2:
        raise SystemExit('Nessun dato ricevuto')
    with open(a.file, 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['t_ms', 'ax_g', 'ay_g', 'az_g', 'gx_dps', 'gy_dps', 'gz_dps'])
        w.writerows([[round(x, 4) for x in r] for r in righe])
    durata = (righe[-1][0] - righe[0][0]) / 1000
    print('%d campioni, %.1f Hz, pacchetti persi: %d -> %s'
          % (len(righe), (len(righe) - 1) / durata, persi(pacchetti), a.file))


if __name__ == '__main__':
    main()
