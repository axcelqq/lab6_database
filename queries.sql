-- 1. Все приёмы
SELECT a.id AS "ID", p.name AS "Питомец", o.full_name AS "Владелец",
       v.full_name AS "Ветеринар", s.name AS "Услуга",
       a.visit_date AS "Дата", a.diagnosis AS "Диагноз"
FROM appointments a
JOIN pets p ON a.pet_id = p.id
JOIN owners o ON p.owner_id = o.id
JOIN veterinarians v ON a.veterinarian_id = v.id
JOIN services s ON a.service_id = s.id
ORDER BY a.visit_date DESC, a.id;

-- 2. Питомцы и владельцы
SELECT p.name AS "Питомец", p.species AS "Вид", p.age AS "Возраст",
       o.full_name AS "Владелец", o.phone AS "Телефон"
FROM pets p
JOIN owners o ON p.owner_id = o.id
ORDER BY p.name;

-- 3. Список собак
SELECT name AS "Кличка", age AS "Возраст"
FROM pets
WHERE species = 'Собака';

-- 4. Услуги дороже 1200 рублей
SELECT name AS "Услуга", price AS "Цена, руб."
FROM services
WHERE price > 1200
ORDER BY price DESC;

-- 5. Количество приёмов у каждого ветеринара
SELECT v.full_name AS "Ветеринар", COUNT(a.id) AS "Приёмов"
FROM veterinarians v
LEFT JOIN appointments a ON v.id = a.veterinarian_id
GROUP BY v.id, v.full_name
ORDER BY COUNT(a.id) DESC, v.full_name;

-- 6. Владельцы с несколькими питомцами
SELECT o.full_name AS "Владелец", COUNT(p.id) AS "Питомцев"
FROM owners o
JOIN pets p ON o.id = p.owner_id
GROUP BY o.id, o.full_name
HAVING COUNT(p.id) > 1;

-- 7. Общая стоимость услуг по владельцам
SELECT o.full_name AS "Владелец", SUM(s.price) AS "Сумма, руб."
FROM owners o
JOIN pets p ON o.id = p.owner_id
JOIN appointments a ON p.id = a.pet_id
JOIN services s ON a.service_id = s.id
GROUP BY o.id, o.full_name
ORDER BY SUM(s.price) DESC;

-- 8. Питомцы без приёмов
SELECT p.name AS "Питомец", p.species AS "Вид"
FROM pets p
LEFT JOIN appointments a ON p.id = a.pet_id
WHERE a.id IS NULL;

-- 9. Услуги дороже средней цены
SELECT name AS "Услуга", price AS "Цена, руб."
FROM services
WHERE price > (SELECT AVG(price) FROM services);

-- 10. Популярность услуг
SELECT s.name AS "Услуга", COUNT(a.id) AS "Приёмов"
FROM appointments a
RIGHT JOIN services s ON a.service_id = s.id
GROUP BY s.id, s.name
ORDER BY COUNT(a.id) DESC, s.name;
