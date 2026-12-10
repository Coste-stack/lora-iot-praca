// Mediany RSSI i SNR obu bram oraz liczba ramek w każdej fazie testu.

// odbiory z jednej fazy, z nazwą fazy w kolumnie "faza"
faza = (nazwa, start, stop) => from(bucket: "lora")
    |> range(start: start, stop: stop)
    |> filter(fn: (r) => r._measurement == "uplink")
    |> filter(fn: (r) => r._field == "rssi_ttn" or r._field == "rssi_cs" or r._field == "snr_ttn" or r._field == "snr_cs")
    |> set(key: "faza", value: nazwa)

dane = union(tables: [
    faza(nazwa: "1 ten sam pokój", start: 2026-12-06T17:32:00+01:00, stop: 2026-12-06T17:40:00+01:00),
    faza(nazwa: "2 drugi pokój", start: 2026-12-06T17:40:00+01:00, stop: 2026-12-06T17:46:00+01:00),
    faza(nazwa: "3 anteny bram obok siebie", start: 2026-12-06T17:46:00+01:00, stop: 2026-12-06T17:51:00+01:00),
    faza(nazwa: "4 bramy pod poduszkami", start: 2026-12-06T17:51:00+01:00, stop: 2026-12-06T17:59:00+01:00),
    faza(nazwa: "5 korytarz", start: 2026-12-06T17:59:00+01:00, stop: 2026-12-06T18:14:00+01:00),
    faza(nazwa: "6 ten sam pokój", start: 2026-12-06T18:14:00+01:00, stop: 2026-12-06T18:23:00+01:00),
    faza(nazwa: "7 ta sama wysokość", start: 2026-12-06T18:23:00+01:00, stop: 2026-12-06T18:32:00+01:00),
    faza(nazwa: "8 inne miejsce w pokoju", start: 2026-12-06T18:32:00+01:00, stop: 2026-12-06T18:36:00+01:00),
])
    |> group(columns: ["faza", "_field"])

dane
    |> median()
    |> group()
    |> pivot(rowKey: ["faza"], columnKey: ["_field"], valueColumn: "_value")
    |> sort(columns: ["faza"])
    |> yield(name: "mediana")

dane
    |> filter(fn: (r) => r._field == "rssi_ttn" or r._field == "rssi_cs")
    |> count()
    |> group()
    |> pivot(rowKey: ["faza"], columnKey: ["_field"], valueColumn: "_value")
    |> sort(columns: ["faza"])
    |> yield(name: "liczba")
