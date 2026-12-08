-- Bramy, aplikacja, profil i urządzenia przepisane z ChirpStack w WSL.
-- Wykonuje go usługa chirpstack-data z docker-compose.yml przy każdym starcie.
-- ON CONFLICT DO NOTHING pomija to, co już jest w bazie.

-- bramy
INSERT INTO gateway (gateway_id, tenant_id, name, description, created_at, updated_at,
    latitude, longitude, altitude, stats_interval_secs, tags, properties, downlink_priority)
VALUES
    ('\xb827ebfffe20b327', (SELECT id FROM tenant WHERE name = 'ChirpStack'), 'lora-gateway-01', '', now(), now(),
        50.0642, 19.7755, 0, 30, '{}', '{}', 10),
    ('\x70b3d57ed0070a2b', (SELECT id FROM tenant WHERE name = 'ChirpStack'), 'lora-gateway-02', '', now(), now(),
        50.0677, 19.9677, 0, 30, '{}', '{}', 10)
ON CONFLICT DO NOTHING;

-- aplikacja
INSERT INTO application (id, tenant_id, name, description, created_at, updated_at, tags)
VALUES ('002e8d3e-014f-441a-8d7a-06a3cc5610f5', (SELECT id FROM tenant WHERE name = 'ChirpStack'), 'lora-app-01', '',
    now(), now(), '{}')
ON CONFLICT DO NOTHING;

-- profil urządzenia: RAK811, EU868, LoRaWAN 1.0.3, OTAA
INSERT INTO device_profile (id, tenant_id, name, description, created_at, updated_at, tags,
    region, mac_version, reg_params_revision, adr_algorithm_id, supports_otaa, supports_class_b, supports_class_c,
    uplink_interval, device_status_req_interval, flush_queue_on_activate, payload_codec_runtime, payload_codec_script,
    measurements, auto_detect_measurements, allow_roaming, rx1_delay, app_layer_params,
    firmware_version, vendor_profile_id, supported_uplink_data_rates)
VALUES ('81a29970-2a65-4c9c-af06-60c7ab80b8c4', (SELECT id FROM tenant WHERE name = 'ChirpStack'), 'RAK811-EU868-OTAA', '',
    now(), now(), '{}',
    'EU868', '1.0.3', 'A', 'default', true, false, false,
    3600, 1, true, 'NONE', '',
    '{}', true, false, 0, '{"ts003_f_port": 202, "ts004_f_port": 201, "ts005_f_port": 200}',
    '', 0, '{}')
ON CONFLICT DO NOTHING;

-- profil urządzenia ABP: jak wyżej, ale bez OTAA (rx1_delay 0 = domyślne 1 s z regionu)
INSERT INTO device_profile (id, tenant_id, name, description, created_at, updated_at, tags,
    region, mac_version, reg_params_revision, adr_algorithm_id, supports_otaa, supports_class_b, supports_class_c,
    uplink_interval, device_status_req_interval, flush_queue_on_activate, payload_codec_runtime, payload_codec_script,
    measurements, auto_detect_measurements, allow_roaming, rx1_delay, app_layer_params,
    firmware_version, vendor_profile_id, supported_uplink_data_rates)
VALUES ('fa7b7ab3-7d17-4a97-bb9c-a126c00f136e', (SELECT id FROM tenant WHERE name = 'ChirpStack'), 'RAK811-EU868-ABP', '',
    now(), now(), '{}',
    'EU868', '1.0.3', 'A', 'default', false, false, false,
    3600, 1, true, 'NONE', '',
    '{}', true, false, 0, '{"ts003_f_port": 202, "ts004_f_port": 201, "ts005_f_port": 200}',
    '', 0, '{}')
ON CONFLICT DO NOTHING;

-- urządzenia. rak-02 to płytka w trybie ABP (LORA_ABP 1 w firmware): te same klucze sesji co w TTN, więc obie sieci
-- odczytają ramkę. Licznik ramek nie jest sprawdzany, bo po restarcie płytki liczy od zera. DevAddr i klucze sesji
-- wpisuje się w panelu ChirpStack (zakładka Activation), bo ChirpStack trzyma sesję binarnie.
INSERT INTO device (dev_eui, application_id, device_profile_id, name, description, created_at, updated_at,
    join_eui, is_disabled, enabled_class, external_power_source, skip_fcnt_check, f_cnt_up, tags, variables, app_layer_params)
VALUES
    ('\x70b3d57ed0070a32', '002e8d3e-014f-441a-8d7a-06a3cc5610f5', '81a29970-2a65-4c9c-af06-60c7ab80b8c4', 'rak-04', '',
        now(), now(), '\x70b3d57ed00433f2', false, 'A', false, false, 0, '{}', '{}', '{"ts004_session_cnt": [0, 0, 0, 0]}'),
    ('\x70b3d57ed0070a2b', '002e8d3e-014f-441a-8d7a-06a3cc5610f5', 'fa7b7ab3-7d17-4a97-bb9c-a126c00f136e', 'rak-02', '',
        now(), now(), '\x70b3d57ed00433f2', false, 'A', false, true, 0, '{}', '{}', '{"ts004_session_cnt": [0, 0, 0, 0]}')
ON CONFLICT DO NOTHING;

-- klucze OTAA rak-04 (w LoRaWAN 1.0.x ChirpStack trzyma AppKey w kolumnie nwk_key)
INSERT INTO device_keys (dev_eui, nwk_key, app_key, gen_app_key, dev_nonces, join_nonce, created_at, updated_at)
VALUES
    ('\x70b3d57ed0070a32', '\x00000000000000000000000000000000', '\x00000000000000000000000000000000', '\x00000000000000000000000000000000', '{}', 0, now(), now())
ON CONFLICT DO NOTHING;
