-- Export as tab-separated UTF-8 with mysql --batch --skip-column-names.
-- Static outdoor and Town Network links. Exclude quest, PK, advocate and account restrictions.
-- Columns are WCID, name, level limits, entrance EW/NS, exit EW/NS and entrance cell.
SELECT w.class_Id,s.value,COALESCE(low.value,0),COALESCE(high.value,0),
ROUND(((i.obj_Cell_Id >> 24)*192+i.origin_X)/240-101.95,6),
ROUND((((i.obj_Cell_Id >> 16)&255)*192+i.origin_Y)/240-101.95,6),
ROUND(((p.obj_Cell_Id >> 24)*192+p.origin_X)/240-101.95,6),
ROUND((((p.obj_Cell_Id >> 16)&255)*192+p.origin_Y)/240-101.95,6),i.obj_Cell_Id
FROM landblock_instance i JOIN weenie w ON w.class_Id=i.weenie_Class_Id AND w.type=7
JOIN weenie_properties_position p ON p.object_Id=w.class_Id AND p.position_Type=2
JOIN weenie_properties_string s ON s.object_Id=w.class_Id AND s.type=1
JOIN weenie_properties_int bits ON bits.object_Id=w.class_Id AND bits.type=111
JOIN weenie_properties_int useable ON useable.object_Id=w.class_Id AND useable.type=16 AND useable.value=32
LEFT JOIN weenie_properties_int low ON low.object_Id=w.class_Id AND low.type=86
LEFT JOIN weenie_properties_int high ON high.object_Id=w.class_Id AND high.type=87
WHERE ((i.obj_Cell_Id & 65535)<65 OR (i.obj_Cell_Id >> 16)=7)
AND ((p.obj_Cell_Id & 65535)<65 OR (p.obj_Cell_Id >> 16)=7) AND p.obj_Cell_Id<>0
AND NOT EXISTS (SELECT 1 FROM weenie_properties_string r WHERE r.object_Id=w.class_Id AND r.type IN (33,37))
AND NOT EXISTS (SELECT 1 FROM weenie_properties_bool b WHERE b.object_Id=w.class_Id AND b.type=43 AND b.value)
AND (bits.value IN (1,17,33,49) OR (bits.value=129 AND (p.obj_Cell_Id >> 16)=7))
ORDER BY i.guid;
