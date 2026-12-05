-- Dodatek PostgreSQL wymagany przez ChirpStack (wyszukiwanie po fragmencie tekstu).
-- Wykonuje się raz, przy pierwszym utworzeniu bazy, w usłudze postgres z docker-compose.yml.
CREATE EXTENSION IF NOT EXISTS pg_trgm;
