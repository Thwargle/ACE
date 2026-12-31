-- Export with mysql --batch --skip-column-names. Only known travel items and
-- mapped indoor galleries. Preserve the actual cell for DAT pathfinding.
-- kind, WCID, display name, original portal, min/max level, entry cell/x/y,
-- exit cell/x/y, required quest flag (or -).
SELECT 'exit' kind,w.class_Id id,s.value label,w.class_Id original,
 COALESCE(lo.value,0) minimum,COALESCE(hi.value,0) maximum,
 i.obj_Cell_Id entry_cell,i.origin_X x,i.origin_Y y,
 p.obj_Cell_Id exit_cell,p.origin_X ex,p.origin_Y ey,COALESCE(q.value,'-') flag
FROM landblock_instance i JOIN weenie w ON w.class_Id=i.weenie_Class_Id AND w.type=7
JOIN weenie_properties_string s ON s.object_Id=w.class_Id AND s.type=1
JOIN weenie_properties_position p ON p.object_Id=w.class_Id AND p.position_Type=2
JOIN weenie_properties_int u ON u.object_Id=w.class_Id AND u.type=16 AND u.value=32
JOIN weenie_properties_int bits ON bits.object_Id=w.class_Id AND bits.type=111 AND bits.value IN (1,17,33,49)
LEFT JOIN weenie_properties_int lo ON lo.object_Id=w.class_Id AND lo.type=86
LEFT JOIN weenie_properties_int hi ON hi.object_Id=w.class_Id AND hi.type=87
LEFT JOIN weenie_properties_string q ON q.object_Id=w.class_Id AND q.type=37
WHERE ((i.obj_Cell_Id>>16=0x8a02 AND (p.obj_Cell_Id&65535) BETWEEN 1 AND 64)
 OR (i.obj_Cell_Id>>16=7 AND p.obj_Cell_Id>>16=0x8a02))
AND NOT EXISTS (SELECT 1 FROM weenie_properties_string r WHERE r.object_Id=w.class_Id AND r.type=33)
AND NOT EXISTS (SELECT 1 FROM weenie_properties_bool b WHERE b.object_Id=w.class_Id AND b.type=43 AND b.value)
UNION ALL
SELECT 'summon',w.class_Id,s.value,d.value,COALESCE(lo.value,0),COALESCE(hi.value,0),
 0,0,0,p.obj_Cell_Id,p.origin_X,p.origin_Y,'-'
FROM weenie w
JOIN weenie_properties_string s ON s.object_Id=w.class_Id AND s.type=1
JOIN weenie_properties_d_i_d cast_spell ON cast_spell.object_Id=w.class_Id AND cast_spell.type=28 AND cast_spell.value=157
JOIN weenie_properties_d_i_d d ON d.object_Id=w.class_Id AND d.type=31
JOIN weenie_properties_position p ON p.object_Id=d.value AND p.position_Type=2
LEFT JOIN weenie_properties_int lo ON lo.object_Id=d.value AND lo.type=86
LEFT JOIN weenie_properties_int hi ON hi.object_Id=d.value AND hi.type=87
WHERE (w.class_Id BETWEEN 8973 AND 8984 OR w.class_Id=43020) AND w.type=38
UNION ALL
SELECT 'direct',s.object_Id,s.value,0,0,0,0,0,0,p.position_Obj_Cell_ID,p.position_Origin_X,p.position_Origin_Y,'-'
FROM weenie_properties_string s
JOIN weenie_properties_d_i_d d ON d.object_Id=s.object_Id AND d.type=28
JOIN spell p ON p.id=d.value
WHERE s.type=1 AND ((s.object_Id=49563 AND p.id=5175) OR (s.object_Id=9042 AND p.id=2358))
ORDER BY kind,id,entry_cell;
