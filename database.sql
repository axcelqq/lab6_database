-- Выполнить один раз в новой базе vet_clinic через pgAdmin (Query Tool).
CREATE TABLE owners (
    id SERIAL PRIMARY KEY,
    full_name VARCHAR(120) NOT NULL,
    phone VARCHAR(25) NOT NULL
);

CREATE TABLE pets (
    id SERIAL PRIMARY KEY,
    owner_id INTEGER NOT NULL REFERENCES owners(id),
    name VARCHAR(60) NOT NULL,
    species VARCHAR(40) NOT NULL,
    age INTEGER NOT NULL CHECK (age >= 0)
);

CREATE TABLE veterinarians (
    id SERIAL PRIMARY KEY,
    full_name VARCHAR(120) NOT NULL,
    specialization VARCHAR(80) NOT NULL
);

CREATE TABLE services (
    id SERIAL PRIMARY KEY,
    name VARCHAR(80) NOT NULL,
    price NUMERIC(10,2) NOT NULL CHECK (price >= 0)
);

CREATE TABLE appointments (
    id SERIAL PRIMARY KEY,
    pet_id INTEGER NOT NULL REFERENCES pets(id),
    veterinarian_id INTEGER NOT NULL REFERENCES veterinarians(id),
    service_id INTEGER NOT NULL REFERENCES services(id),
    visit_date DATE NOT NULL,
    diagnosis TEXT NOT NULL DEFAULT ''
);

INSERT INTO owners (full_name, phone) VALUES
('Иванова Анна', '+7 900 000-00-01'),
('Петров Алексей', '+7 900 000-00-02'),
('Соколова Мария', '+7 900 000-00-03'),
('Кузнецов Иван', '+7 900 000-00-04');

INSERT INTO pets (owner_id, name, species, age) VALUES
(1, 'Барсик', 'Кошка', 3),
(1, 'Мурка', 'Кошка', 5),
(2, 'Рекс', 'Собака', 4),
(3, 'Пушок', 'Кролик', 2),
(4, 'Боня', 'Собака', 1);

INSERT INTO veterinarians (full_name, specialization) VALUES
('Орлова Елена', 'Терапевт'),
('Смирнов Павел', 'Хирург'),
('Волкова Ольга', 'Терапевт');

INSERT INTO services (name, price) VALUES
('Осмотр', 1000), ('Вакцинация', 1500),
('УЗИ', 2200), ('Анализ крови', 1200);

INSERT INTO appointments (pet_id, veterinarian_id, service_id, visit_date, diagnosis) VALUES
(1, 1, 1, '2026-12-10', 'Здоров'),
(3, 1, 2, '2026-12-11', 'Профилактика'),
(2, 2, 3, '2026-12-12', 'Требуется наблюдение'),
(4, 1, 1, '2026-12-13', 'Здоров'),
(1, 2, 4, '2026-12-15', 'Контроль'),
(3, 2, 3, '2026-12-16', 'Здоров');
