-- Read-only export for AutoQuestCoverage.py. Run on the ACE world database
-- with mysql --batch --skip-column-names. Preserve case in the output.
SELECT 'flag',name,min_Delta,max_Solves,message FROM quest ORDER BY name;
SELECT 'object',w.class_Id,w.type,COALESCE(s.value,w.class_Name),
    IF(l.weenie_Class_Id IS NULL,0,1)
FROM weenie w LEFT JOIN weenie_properties_string s ON s.object_Id=w.class_Id AND s.type=1
LEFT JOIN (SELECT DISTINCT weenie_Class_Id FROM landblock_instance) l ON l.weenie_Class_Id=w.class_Id
ORDER BY w.class_Id;
SELECT 'property',object_Id,type,value FROM weenie_properties_string
WHERE type IN (33,34,37,45,48,49,50) ORDER BY object_Id,type;
SELECT 'drop',weenie_Class_Id,object_Id FROM weenie_properties_create_list
WHERE destination_Type IN (8,9) AND weenie_Class_Id>0 ORDER BY weenie_Class_Id,object_Id;
SELECT DISTINCT 'generate',weenie_Class_Id,object_Id FROM weenie_properties_generator
ORDER BY weenie_Class_Id,object_Id;
-- Combine emote rows by recipient and offered class. Several branches can
-- handle the same exchange. Nested awards are not inferred here.
SELECT 'offer',e.object_Id,e.weenie_Class_Id,COUNT(DISTINCT e.id),
    GROUP_CONCAT(DISTINCT a.type ORDER BY a.type),
    GROUP_CONCAT(DISTINCT IF(a.type=3,a.weenie_Class_Id,NULL) ORDER BY a.weenie_Class_Id),
    MIN(e.probability)
FROM weenie_properties_emote e LEFT JOIN weenie_properties_emote_action a ON a.emote_Id=e.id
WHERE e.category=6 AND e.weenie_Class_Id IS NOT NULL
GROUP BY e.object_Id,e.weenie_Class_Id ORDER BY e.object_Id,e.weenie_Class_Id;
-- Strip conditional suffixes such as @KillTaskCompleted.
SELECT DISTINCT 'ref',e.object_Id,a.type,SUBSTRING_INDEX(a.message,'@',1)
FROM weenie_properties_emote e JOIN weenie_properties_emote_action a ON a.emote_Id=e.id
WHERE a.type IN (20,21,22,30,31,32,33,58,60,61,70,79,80,81,82,83,84,85,86,102,103,104,105,106,107,108,109)
  AND a.message IS NOT NULL
ORDER BY e.object_Id,a.type,4;
SELECT 'logic',e.object_Id,GROUP_CONCAT(DISTINCT a.type ORDER BY a.type)
FROM weenie_properties_emote e JOIN weenie_properties_emote_action a ON a.emote_Id=e.id
GROUP BY e.object_Id ORDER BY e.object_Id;

-- Blackmire's proof check is a Refuse emote (inspection). Match the
-- journal to the actual upper-level award, including its branch suffix.
SELECT 'proof', e.object_Id, e.weenie_Class_Id, a.min
FROM weenie_properties_emote e JOIN weenie_properties_emote_action a ON a.emote_Id=e.id
WHERE e.object_Id=42126 AND e.category=1 AND a.type=36 ORDER BY e.weenie_Class_Id;
SELECT 'translation', e.weenie_Class_Id, award.weenie_Class_Id
FROM weenie_properties_emote e JOIN weenie_properties_emote_action levelCheck ON levelCheck.emote_Id=e.id
JOIN weenie_properties_emote branch ON branch.object_Id=e.object_Id AND branch.category=22
    AND branch.quest=REPLACE(levelCheck.message,'Level_1-35','Level_36-9999')
JOIN weenie_properties_emote_action award ON award.emote_Id=branch.id AND award.type=3
WHERE e.object_Id=27117 AND e.category=6 AND levelCheck.type=36 AND levelCheck.max=35
ORDER BY e.weenie_Class_Id;
-- Each possible branch must grant the expected item. Do not merge
-- the random extras from different rolls into one guaranteed award.
SELECT 'event', e.weenie_Class_Id, branch.id,
    GROUP_CONCAT(DISTINCT IF(a.type=3,a.weenie_Class_Id,NULL) ORDER BY a.weenie_Class_Id)
FROM weenie_properties_emote e JOIN weenie_properties_emote_action triggerAction
    ON triggerAction.emote_Id=e.id AND triggerAction.type=67
JOIN weenie_properties_emote branch ON branch.object_Id=e.object_Id AND branch.category=32
    AND branch.quest=triggerAction.message
LEFT JOIN weenie_properties_emote_action a ON a.emote_Id=branch.id
WHERE e.object_Id=11810 AND e.category=6 AND e.weenie_Class_Id IN (25959,25980)
GROUP BY e.weenie_Class_Id,branch.id ORDER BY e.weenie_Class_Id,branch.id;
