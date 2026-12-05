CREATE DATABASE IF NOT EXISTS iluminat_stradal_iot;
USE iluminat_stradal_iot;

CREATE TABLE dispozitive_iluminat (
    id_dispozitiv INT AUTO_INCREMENT PRIMARY KEY,
    cod_nod VARCHAR(32) NOT NULL UNIQUE,
    locatie_amplasare VARCHAR(100) NOT NULL,
    adresa_ip VARCHAR(45) NULL,
    stare_online BOOLEAN DEFAULT TRUE,
    data_inregistrare TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE telemetrie_stare (
    id_telemetrie BIGINT AUTO_INCREMENT PRIMARY KEY,
    id_dispozitiv INT NOT NULL,
    regim_lumina ENUM('ZI', 'NOAPTE') NOT NULL,
    prezenta_pir BOOLEAN NOT NULL,
    nivel_pwm_procent TINYINT UNSIGNED NOT NULL,
    timestamp_citire TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (id_dispozitiv) REFERENCES dispozitive_iluminat(id_dispozitiv) ON DELETE CASCADE
);

CREATE TABLE evenimente_alerta (
    id_alerta BIGINT AUTO_INCREMENT PRIMARY KEY,
    id_dispozitiv INT NOT NULL,
    tip_alerta VARCHAR(50) NOT NULL,
    mesaj_notificare TEXT NOT NULL,
    canal_ntfy VARCHAR(64) NOT NULL,
    cod_raspuns_http SMALLINT NULL,
    timestamp_alerta TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (id_dispozitiv) REFERENCES dispozitive_iluminat(id_dispozitiv) ON DELETE CASCADE
);

CREATE TABLE configuratii_praguri (
    id_config INT AUTO_INCREMENT PRIMARY KEY,
    id_dispozitiv INT NOT NULL UNIQUE,
    pwm_veghe_procent TINYINT UNSIGNED DEFAULT 19,
    durata_maxim_sec INT DEFAULT 5,
    cooldown_ntfy_sec INT DEFAULT 15,
    FOREIGN KEY (id_dispozitiv) REFERENCES dispozitive_iluminat(id_dispozitiv) ON DELETE CASCADE
);
