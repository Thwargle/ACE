-- Read-only input to AutoQuestDoors.py. Use mysql --batch --skip-column-names.
-- Include non-usable doors without a lock as well. They can require a lever.
SELECT a.landblock, a.weenie_Class_Id, a.origin_X, a.origin_Y, a.origin_Z, a.guid,
       COALESCE(k.value, '-'), COALESCE(i.value, 0), COALESCE(b.value+0, 0),
       COALESCE(u.value, 0)
FROM landblock_instance a
JOIN weenie c ON c.class_Id=a.weenie_Class_Id AND c.type=19
LEFT JOIN weenie_properties_string k ON k.object_Id=c.class_Id AND k.type=12
LEFT JOIN weenie_properties_int i ON i.object_Id=c.class_Id AND i.type=38
LEFT JOIN weenie_properties_bool b ON b.object_Id=c.class_Id AND b.type=3
LEFT JOIN weenie_properties_int u ON u.object_Id=c.class_Id AND u.type=16
WHERE b.value+0=1 OR COALESCE(u.value, 0)<=1
ORDER BY a.landblock, a.guid;
