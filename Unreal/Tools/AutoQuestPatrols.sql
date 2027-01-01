-- Export with mysql --batch --skip-column-names against ACE World.
SELECT 'i', weenie_Class_Id, obj_Cell_Id, origin_X, origin_Y, origin_Z
FROM landblock_instance;
SELECT 'e', weenie_Class_Id, landblock, cell_X, cell_Y
FROM encounter;
SELECT 'g', object_Id, weenie_Class_Id, probability, init_Create,
       max_Create, where_Create, obj_Cell_Id, origin_X, origin_Y, delay
FROM weenie_properties_generator;
