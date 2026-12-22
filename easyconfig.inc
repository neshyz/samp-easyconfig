/*
    easyConfig

    Archivos de configuracion JSON en scriptfiles, con valores por defecto.
    Si un campo no existe y se pasa un valor por defecto, ese valor se escribe en el archivo:
    la primera vez que corre el script el archivo se completa solo.
    Un objeto dentro de una configuracion se puede abrir como otra configuracion (cfg_GetNode).

    Depende de: Southclaws/pawn-json (plugin json).
    Incluir despues de <a_samp> / <open.mp>.
*/

#if defined _easyconfig_included
    #endinput
#endif
#define _easyconfig_included

#if !defined _json_included
    #tryinclude <json>
    #if !defined _json_included
        #error "easyconfig needs southclaws json.inc"
    #endif
#endif


// configuraciones abiertas a la vez, contando archivos y sub-configuraciones
#if !defined MAX_CONFIG_FILES
    #define MAX_CONFIG_FILES (256)
#endif

// largo maximo del nombre de un archivo (sin carpeta ni extension) o de la clave de una sub-configuracion, contando el EOS
#if !defined MAX_CONFIG_FILE_NAME
    #define MAX_CONFIG_FILE_NAME (32)
#endif

// ruta de scriptfiles desde la raiz del servidor. el plugin json abre rutas desde ahi, fexist desde scriptfiles.
#if !defined CFG_SCRIPTFILES_PATH
    #define CFG_SCRIPTFILES_PATH "scriptfiles/"
#endif

// carpeta dentro de scriptfiles donde viven las configuraciones. tiene que existir: el plugin no crea carpetas.
#if !defined CFG_DIRECTORY
    #define CFG_DIRECTORY "config/"
#endif

#define CFG_EXTENSION ".json"

// largo maximo del nombre completo de una sub-configuracion en los mensajes de error (archivo.clave.clave)
#define CFG_MAX_FULL_NAME (128)

#if !defined CFG_MAX_PATH
    #define CFG_MAX_PATH (128)
#endif

#define INVALID_CONFIG (Config:-1)

// valores por defecto de los parametros `defaultIfAbsent`: indican que no se paso un valor por defecto
#define CFG_NO_DEFAULT          (cellmin)
#define CFG_NO_DEFAULT_FLOAT    (Float:0x7FFFFFFF) // NaN
#define CFG_NO_DEFAULT_BOOL     (bool:cellmin)
#define CFG_NO_DEFAULT_STRING   "\1;"


/*
    Objeto interno opcional, en un archivo o en cualquier objeto, con opciones para easyconfig sobre como tratarlo:
        "_EASYCONFIG": { "callback": "LoadServerConfig" }
    - callback: funcion publica sin parametros que cfg_Reload llama despues de volver a leer el archivo.
*/
#define CFG_INTERNAL_FIELD "_EASYCONFIG"

// largo maximo del nombre de una funcion publica, contando el EOS
#define CFG_MAX_CALLBACK (32)

// cuantos callbacks distintos se llaman como maximo en un mismo cfg_Reload
#if !defined CFG_MAX_RELOAD_CALLBACKS
    #define CFG_MAX_RELOAD_CALLBACKS (16)
#endif

// codigos de error de JSON_Get* (pawn-json)
#define CFG_JSON_ERR_MISSING    (2)
#define CFG_JSON_ERR_WRONG_TYPE (3)


// tipo de un campo (cfg_GetFieldType). un numero es CFG_TYPE_INT si no tiene decimales en el archivo.
enum CFG_TYPE {
    CFG_TYPE_NONE, // el campo no existe
    CFG_TYPE_INT,
    CFG_TYPE_FLOAT,
    CFG_TYPE_BOOL,
    CFG_TYPE_STRING,
    CFG_TYPE_OBJECT, // se abre con cfg_GetNode
    CFG_TYPE_ARRAY,
    CFG_TYPE_NULL
}


static enum E_CONFIG_DATA {
    bool:E_CONFIG_VALID,
    Node:E_CONFIG_NODE,
    Config:E_CONFIG_PARENT, // INVALID_CONFIG si es un archivo
    E_CONFIG_NAME[MAX_CONFIG_FILE_NAME char] // nombre del archivo, o clave dentro del padre
}

static s_ConfigData[Config:MAX_CONFIG_FILES][E_CONFIG_DATA];


// JSON_SetString recibe el valor como no-const; este alias permite pasarle strings const sin copiarlos
native cfg_JSON_SetString(Node:node, const key[], const value[]) = JSON_SetString;


/*
    API
*/

// abre (o crea, si no existe) scriptfiles/CFG_DIRECTORY/<filename>.json. si ya estaba abierta retorna el mismo id.
forward Config:cfg_File(const filename[]);

/*
    abre el objeto `field` de `config` como otra configuracion y deja su id en `output`.
    si el objeto no existe se crea vacio (salvo createIfAbsent = false). si ya estaba abierto retorna el mismo id.
    retorna false si `field` existe pero no es un objeto.
*/
forward bool:cfg_GetNode(Config:config, const field[], &Config:output, bool:createIfAbsent = true);

// libera la configuracion de memoria, junto con sus sub-configuraciones. no guarda nada: los cambios ya se guardan al momento.
forward bool:cfg_Close(Config:config);

/*
    vuelve a leer el archivo (en una sub-configuracion, el archivo entero). si falla, todo queda como estaba.
    con `runCallbacks` despues llama al callback de "_EASYCONFIG" del archivo y de cada sub-configuracion abierta.
    un cfg_Reload hecho desde un callback no llama callbacks, asi no se recarga en cadena.
*/
forward bool:cfg_Reload(Config:config, bool:runCallbacks = true);

// escribe la configuracion en su archivo (una sub-configuracion se copia antes en sus padres)
forward bool:cfg_Save(Config:config);

forward bool:cfg_IsValid(Config:config);

// nombre del archivo, o clave del objeto si es una sub-configuracion
forward bool:cfg_GetName(Config:config, output[], const size = sizeof(output));

// configuracion de la que se saco una sub-configuracion. INVALID_CONFIG si es un archivo.
forward Config:cfg_GetParent(Config:config);

// nombre completo: "archivo", o "archivo.clave.clave" en una sub-configuracion
forward bool:cfg_GetFullName(Config:config, output[], const size = sizeof(output));

// true si el campo existe en la configuracion (de cualquier tipo)
forward bool:cfg_HasField(Config:config, const field[]);

// cantidad de campos de la configuracion. junto con cfg_GetFieldName sirve para recorrerlos:
// for(new i, count = cfg_GetFieldCount(config); i < count; i++) { cfg_GetFieldName(config, i, field); ... }
forward cfg_GetFieldCount(Config:config);
forward bool:cfg_GetFieldName(Config:config, index, output[], const size = sizeof(output));
forward CFG_TYPE:cfg_GetFieldType(Config:config, const field[]);

/*
    Getters. Todos funcionan igual:
    - el campo existe con el tipo correcto: se copia en `output` y retorna true.
    - el campo no existe y hay `defaultIfAbsent`: `output` toma el default, se escribe en el archivo y retorna true.
    - el campo no existe y no hay default: retorna false y `output` no cambia.
    - el campo es de otro tipo, o la configuracion es invalida: retorna false y, si hay default, `output` lo toma
      (el archivo no se toca).
*/
forward bool:cfg_GetInt(Config:config, const field[], &output, defaultIfAbsent = CFG_NO_DEFAULT);
forward bool:cfg_GetFloat(Config:config, const field[], &Float:output, Float:defaultIfAbsent = CFG_NO_DEFAULT_FLOAT);
forward bool:cfg_GetBool(Config:config, const field[], &bool:output, bool:defaultIfAbsent = CFG_NO_DEFAULT_BOOL);
forward bool:cfg_GetString(Config:config, const field[], output[], const defaultIfAbsent[] = CFG_NO_DEFAULT_STRING, const size = sizeof(output));

// setters: escriben el campo (lo crean o lo pisan) y guardan el archivo
forward bool:cfg_SetInt(Config:config, const field[], value);
forward bool:cfg_SetFloat(Config:config, const field[], Float:value);
forward bool:cfg_SetBool(Config:config, const field[], bool:value);
forward bool:cfg_SetString(Config:config, const field[], const value[]);

// callback de recarga ("_EASYCONFIG.callback"): la funcion publica sin parametros que cfg_Reload llama.
// el setter lo escribe (o lo pisa) y guarda el archivo. el getter retorna false si no hay callback.
forward bool:cfg_SetCallback(Config:config, const callback[]);
forward bool:cfg_GetCallback(Config:config, output[], const size = sizeof(output));

/*
    Arrays de texto. Para listas que se editan a mano agregando o sacando elementos, sin numerar claves:
        "puntos": ["1.0 2.0 3.0", "4.0 5.0 6.0"]
*/
// cantidad de elementos del array, o -1 si el campo no existe o no es un array
forward cfg_GetArrayLength(Config:config, const field[]);
// copia el elemento `index` en `output`. false si no existe o no es un string (`output` queda vacio)
forward bool:cfg_GetArrayString(Config:config, const field[], index, output[], const size = sizeof(output));
// deja el campo como un array vacio (lo crea, lo vacia o pisa otro tipo)
forward bool:cfg_ClearArray(Config:config, const field[], bool:save = true);
// agrega `value` al final del array; si el campo no existe lo crea. false si el campo es de otro tipo.
// con `save` en false no guarda el archivo: sirve para agregar varios y llamar a cfg_Save una vez.
forward bool:cfg_AppendArrayString(Config:config, const field[], const value[], bool:save = true);


/*
    Internas
*/

static stock cfg_FormatPath(const name[], output[], const size = sizeof(output), bool:fromServerRoot = true)
{
    if(fromServerRoot) {
        format(output, size, CFG_SCRIPTFILES_PATH CFG_DIRECTORY "%s" CFG_EXTENSION, name);
    } else {
        format(output, size, CFG_DIRECTORY "%s" CFG_EXTENSION, name);
    }
}

// busca una configuracion abierta por nombre. con parent = INVALID_CONFIG busca archivos.
static stock Config:cfg_FindByName(const name[], Config:parent)
{
    new current[MAX_CONFIG_FILE_NAME];

    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(!s_ConfigData[i][E_CONFIG_VALID] || s_ConfigData[i][E_CONFIG_PARENT] != parent) {
            continue;
        }

        strunpack(current, s_ConfigData[i][E_CONFIG_NAME]);
        if(!strcmp(current, name)) {
            return i;
        }
    }
    return INVALID_CONFIG;
}

static stock Config:cfg_FindFreeSlot()
{
    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(!s_ConfigData[i][E_CONFIG_VALID]) {
            return i;
        }
    }
    return INVALID_CONFIG;
}

// lee el archivo en un nodo nuevo (o crea un objeto vacio si el archivo no existe). `created` indica lo segundo.
static stock bool:cfg_LoadNode(const name[], &Node:node, &bool:created)
{
    new path[CFG_MAX_PATH];
    created = false;

    cfg_FormatPath(name, path, .fromServerRoot = false);
    if(!fexist(path)) {
        node = JSON_Object();
        created = true;
    }
    else {
        cfg_FormatPath(name, path);

        new error = JSON_ParseFile(path, node);
        if(error != 0) {
            printf("[easyConfig] no se pudo leer \"%s\" (error %d: %s)", path, error, (error == 3) ? ("JSON invalido") : ("no se pudo abrir"));
            return false;
        }

        if(JSON_NodeType(node) != JSON_NODE_OBJECT) {
            printf("[easyConfig] \"%s\" tiene que ser un objeto JSON ({ ... })", path);
            JSON_Cleanup(node);
            return false;
        }
    }

    // el nodo vive mientras la configuracion este abierta: sin esto el GC de pawn-json lo borra al salir de scope
    JSON_ToggleGC(node, false);
    return true;
}

static stock Config:cfg_GetRoot(Config:config)
{
    while(s_ConfigData[config][E_CONFIG_PARENT] != INVALID_CONFIG) {
        config = s_ConfigData[config][E_CONFIG_PARENT];
    }
    return config;
}

stock bool:cfg_GetFullName(Config:config, output[], const size = sizeof(output))
{
    if(!cfg_IsValid(config)) {
        output[0] = EOS;
        return false;
    }

    new Config:parent = s_ConfigData[config][E_CONFIG_PARENT], name[MAX_CONFIG_FILE_NAME];

    if(parent != INVALID_CONFIG) {
        cfg_GetFullName(parent, output, size);
        strcat(output, ".", size);
    } else {
        output[0] = EOS;
    }

    strunpack(name, s_ConfigData[config][E_CONFIG_NAME]);
    strcat(output, name, size);
    return true;
}

// copia el objeto `field` de `parent` en un nodo nuevo. 0 = ok, 1 = no existe, 2 = no es un objeto.
static stock cfg_ExtractObject(Config:parent, const field[], &Node:node)
{
    if(JSON_GetObject(s_ConfigData[parent][E_CONFIG_NODE], field, node) != 0) {
        return 1;
    }

    if(JSON_NodeType(node) != JSON_NODE_OBJECT) {
        JSON_Cleanup(node);
        return 2;
    }

    // igual que en cfg_LoadNode: el nodo vive mientras la configuracion este abierta
    JSON_ToggleGC(node, false);
    return 0;
}

// despues de un reload: vuelve a sacar del padre los nodos de las sub-configuraciones abiertas
static stock cfg_RefreshChildren(Config:parent)
{
    new name[MAX_CONFIG_FILE_NAME], Node:node;

    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(!s_ConfigData[i][E_CONFIG_VALID] || s_ConfigData[i][E_CONFIG_PARENT] != parent) {
            continue;
        }

        // si el objeto ya no esta en el archivo queda vacio: los getters vuelven a escribir sus defaults
        strunpack(name, s_ConfigData[i][E_CONFIG_NAME]);
        if(cfg_ExtractObject(parent, name, node) != 0) {
            node = JSON_Object();
            JSON_ToggleGC(node, false);
        }

        JSON_Cleanup(s_ConfigData[i][E_CONFIG_NODE]);
        s_ConfigData[i][E_CONFIG_NODE] = node;

        cfg_RefreshChildren(i);
    }
}

// llamada cuando un JSON_Get* falla. retorna true si hay que escribir el default en el archivo.
static stock bool:cfg_HandleGetError(Config:config, const field[], error, bool:hasDefault, const type[])
{
    new name[CFG_MAX_FULL_NAME];
    cfg_GetFullName(config, name);

    if(error == CFG_JSON_ERR_WRONG_TYPE) {
        printf("[easyConfig] %s: el campo \"%s\" no es de tipo %s%s", name, field, type, hasDefault ? (", se usa el valor por defecto") : (""));
        return false;
    }

    if(!hasDefault) {
        printf("[easyConfig] %s: falta el campo \"%s\" (%s) y no tiene valor por defecto", name, field, type);
        return false;
    }
    return true;
}


/*
    Implementacion
*/

stock Config:cfg_File(const filename[])
{
    new len = strlen(filename);
    if(len == 0 || len >= MAX_CONFIG_FILE_NAME) {
        printf("[easyConfig] nombre invalido: \"%s\" (largo maximo: %d)", filename, MAX_CONFIG_FILE_NAME - 1);
        return INVALID_CONFIG;
    }

    new Config:config = cfg_FindByName(filename, INVALID_CONFIG);
    if(config != INVALID_CONFIG) {
        return config;
    }

    config = cfg_FindFreeSlot();
    if(config == INVALID_CONFIG) {
        printf("[easyConfig] no se pudo abrir \"%s\": se alcanzo MAX_CONFIG_FILES", filename);
        return INVALID_CONFIG;
    }

    new Node:node, bool:created;
    if(!cfg_LoadNode(filename, node, created)) {
        return INVALID_CONFIG;
    }

    s_ConfigData[config][E_CONFIG_VALID] = true;
    s_ConfigData[config][E_CONFIG_NODE] = node;
    s_ConfigData[config][E_CONFIG_PARENT] = INVALID_CONFIG;
    strpack(s_ConfigData[config][E_CONFIG_NAME], filename, MAX_CONFIG_FILE_NAME char);

    // se crea el archivo ya, asi un error de carpeta se ve al abrir y no en el primer default
    if(created) {
        cfg_Save(config);
    }
    return config;
}

stock bool:cfg_GetNode(Config:config, const field[], &Config:output, bool:createIfAbsent = true)
{
    output = INVALID_CONFIG;

    if(!cfg_IsValid(config)) {
        return false;
    }

    new name[CFG_MAX_FULL_NAME], len = strlen(field);
    if(len == 0 || len >= MAX_CONFIG_FILE_NAME) {
        cfg_GetFullName(config, name);
        printf("[easyConfig] %s: clave invalida \"%s\" (largo maximo: %d)", name, field, MAX_CONFIG_FILE_NAME - 1);
        return false;
    }

    new Config:child = cfg_FindByName(field, config);
    if(child != INVALID_CONFIG) {
        output = child;
        return true;
    }

    child = cfg_FindFreeSlot();
    if(child == INVALID_CONFIG) {
        cfg_GetFullName(config, name);
        printf("[easyConfig] %s: no se pudo abrir \"%s\": se alcanzo MAX_CONFIG_FILES", name, field);
        return false;
    }

    new Node:node, bool:created = false;
    switch(cfg_ExtractObject(config, field, node)) {
        case 1: {
            if(!createIfAbsent) {
                return false;
            }

            node = JSON_Object();
            JSON_ToggleGC(node, false);
            created = true;
        }
        case 2: {
            cfg_GetFullName(config, name);
            printf("[easyConfig] %s: el campo \"%s\" no es un objeto", name, field);
            return false;
        }
    }

    s_ConfigData[child][E_CONFIG_VALID] = true;
    s_ConfigData[child][E_CONFIG_NODE] = node;
    s_ConfigData[child][E_CONFIG_PARENT] = config;
    strpack(s_ConfigData[child][E_CONFIG_NAME], field, MAX_CONFIG_FILE_NAME char);

    // el objeto vacio se escribe ya, igual que un archivo nuevo en cfg_File
    if(created) {
        cfg_Save(child);
    }

    output = child;
    return true;
}

stock bool:cfg_Close(Config:config)
{
    if(!cfg_IsValid(config)) {
        return false;
    }

    // una sub-configuracion sin su padre no tendria donde guardarse
    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(s_ConfigData[i][E_CONFIG_VALID] && s_ConfigData[i][E_CONFIG_PARENT] == config) {
            cfg_Close(i);
        }
    }

    JSON_Cleanup(s_ConfigData[config][E_CONFIG_NODE]);
    s_ConfigData[config][E_CONFIG_NODE] = Node:0;
    s_ConfigData[config][E_CONFIG_PARENT] = INVALID_CONFIG;
    s_ConfigData[config][E_CONFIG_NAME][0] = EOS;
    s_ConfigData[config][E_CONFIG_VALID] = false;
    return true;
}

// true mientras cfg_Reload llama callbacks: un reload desde un callback no vuelve a llamarlos
static bool:s_RunningCallbacks;

stock bool:cfg_Reload(Config:config, bool:runCallbacks = true)
{
    if(!cfg_IsValid(config)) {
        return false;
    }

    config = cfg_GetRoot(config);

    new name[MAX_CONFIG_FILE_NAME], Node:node, bool:created;
    strunpack(name, s_ConfigData[config][E_CONFIG_NAME]);

    if(!cfg_LoadNode(name, node, created)) {
        return false;
    }

    JSON_Cleanup(s_ConfigData[config][E_CONFIG_NODE]);
    s_ConfigData[config][E_CONFIG_NODE] = node;
    cfg_RefreshChildren(config);

    if(created) {
        cfg_Save(config);
    }

    if(runCallbacks && !s_RunningCallbacks) {
        s_RunningCallbacks = true;
        cfg_RunCallbacks(config);
        s_RunningCallbacks = false;
    }
    return true;
}

stock bool:cfg_Save(Config:config)
{
    if(!cfg_IsValid(config)) {
        return false;
    }

    new name[MAX_CONFIG_FILE_NAME], path[CFG_MAX_PATH];

    // cada sub-configuracion tiene su propia copia del objeto: se copia en el padre hasta llegar al archivo.
    // JSON_SetObject no consume el nodo porque tiene el GC desactivado.
    while(s_ConfigData[config][E_CONFIG_PARENT] != INVALID_CONFIG) {
        new Config:parent = s_ConfigData[config][E_CONFIG_PARENT];

        strunpack(name, s_ConfigData[config][E_CONFIG_NAME]);
        JSON_SetObject(s_ConfigData[parent][E_CONFIG_NODE], name, s_ConfigData[config][E_CONFIG_NODE]);
        config = parent;
    }

    strunpack(name, s_ConfigData[config][E_CONFIG_NAME]);
    cfg_FormatPath(name, path);

    if(JSON_SaveFile(path, s_ConfigData[config][E_CONFIG_NODE], true) != 0) {
        printf("[easyConfig] no se pudo guardar \"%s\" (existe la carpeta \"" CFG_SCRIPTFILES_PATH CFG_DIRECTORY "\"?)", path);
        return false;
    }
    return true;
}

stock bool:cfg_IsValid(Config:config)
{
    return (Config:0 <= config < Config:MAX_CONFIG_FILES) && s_ConfigData[config][E_CONFIG_VALID];
}

stock bool:cfg_GetName(Config:config, output[], const size = sizeof(output))
{
    if(!cfg_IsValid(config)) {
        return false;
    }

    strunpack(output, s_ConfigData[config][E_CONFIG_NAME], size);
    return true;
}

stock Config:cfg_GetParent(Config:config)
{
    if(!cfg_IsValid(config)) {
        return INVALID_CONFIG;
    }
    return s_ConfigData[config][E_CONFIG_PARENT];
}

stock bool:cfg_HasField(Config:config, const field[])
{
    if(!cfg_IsValid(config)) {
        return false;
    }

    // JSON_GetType no sirve: retorna 0 (JSON_NODE_NUMBER) tambien cuando el campo no existe
    new Node:value;
    if(JSON_GetObject(s_ConfigData[config][E_CONFIG_NODE], field, value) != 0) {
        return false;
    }

    JSON_Cleanup(value);
    return true;
}

stock cfg_GetFieldCount(Config:config)
{
    if(!cfg_IsValid(config)) {
        return 0;
    }

    // pawn-json no da la cantidad de claves: JSON_Keys falla al pasarse del final
    new count, key[2];
    while(JSON_Keys(s_ConfigData[config][E_CONFIG_NODE], count, key) == 0) {
        count++;
    }
    return count;
}

stock bool:cfg_GetFieldName(Config:config, index, output[], const size = sizeof(output))
{
    if(!cfg_IsValid(config) || index < 0) {
        return false;
    }
    return JSON_Keys(s_ConfigData[config][E_CONFIG_NODE], index, output, size) == 0;
}

stock CFG_TYPE:cfg_GetFieldType(Config:config, const field[])
{
    // JSON_GetType retorna JSON_NODE_NUMBER tambien cuando el campo no existe
    if(!cfg_HasField(config, field)) {
        return CFG_TYPE_NONE;
    }

    switch(JSON_GetType(s_ConfigData[config][E_CONFIG_NODE], field)) {
        case JSON_NODE_NUMBER: {
            // JSON_GetInt solo acepta numeros sin decimales
            new value;
            return (JSON_GetInt(s_ConfigData[config][E_CONFIG_NODE], field, value) == 0) ? CFG_TYPE_INT : CFG_TYPE_FLOAT;
        }
        case JSON_NODE_BOOLEAN: return CFG_TYPE_BOOL;
        case JSON_NODE_STRING:  return CFG_TYPE_STRING;
        case JSON_NODE_OBJECT:  return CFG_TYPE_OBJECT;
        case JSON_NODE_ARRAY:   return CFG_TYPE_ARRAY;
    }
    return CFG_TYPE_NULL;
}


stock bool:cfg_GetInt(Config:config, const field[], &output, defaultIfAbsent = CFG_NO_DEFAULT)
{
    new bool:hasDefault = (defaultIfAbsent != CFG_NO_DEFAULT);

    if(!cfg_IsValid(config)) {
        if(hasDefault) output = defaultIfAbsent;
        return false;
    }

    new error = JSON_GetInt(s_ConfigData[config][E_CONFIG_NODE], field, output);
    if(error == 0) {
        return true;
    }

    if(hasDefault) output = defaultIfAbsent;
    if(!cfg_HandleGetError(config, field, error, hasDefault, "int")) {
        return false;
    }

    JSON_SetInt(s_ConfigData[config][E_CONFIG_NODE], field, defaultIfAbsent);
    cfg_Save(config);
    return true;
}

stock bool:cfg_GetFloat(Config:config, const field[], &Float:output, Float:defaultIfAbsent = CFG_NO_DEFAULT_FLOAT)
{
    // se comparan los bits: NaN nunca es igual a si mismo como float
    new bool:hasDefault = (_:defaultIfAbsent != _:CFG_NO_DEFAULT_FLOAT);

    if(!cfg_IsValid(config)) {
        if(hasDefault) output = defaultIfAbsent;
        return false;
    }

    new error = JSON_GetFloat(s_ConfigData[config][E_CONFIG_NODE], field, output);
    if(error == 0) {
        return true;
    }

    if(hasDefault) output = defaultIfAbsent;
    if(!cfg_HandleGetError(config, field, error, hasDefault, "float")) {
        return false;
    }

    JSON_SetFloat(s_ConfigData[config][E_CONFIG_NODE], field, defaultIfAbsent);
    cfg_Save(config);
    return true;
}

stock bool:cfg_GetBool(Config:config, const field[], &bool:output, bool:defaultIfAbsent = CFG_NO_DEFAULT_BOOL)
{
    new bool:hasDefault = (_:defaultIfAbsent != _:CFG_NO_DEFAULT_BOOL);

    if(!cfg_IsValid(config)) {
        if(hasDefault) output = defaultIfAbsent;
        return false;
    }

    new error = JSON_GetBool(s_ConfigData[config][E_CONFIG_NODE], field, output);
    if(error == 0) {
        return true;
    }

    if(hasDefault) output = defaultIfAbsent;
    if(!cfg_HandleGetError(config, field, error, hasDefault, "bool")) {
        return false;
    }

    JSON_SetBool(s_ConfigData[config][E_CONFIG_NODE], field, defaultIfAbsent);
    cfg_Save(config);
    return true;
}

stock bool:cfg_GetString(Config:config, const field[], output[], const defaultIfAbsent[] = CFG_NO_DEFAULT_STRING, const size = sizeof(output))
{
    new bool:hasDefault = !(defaultIfAbsent[0] == '\1' && defaultIfAbsent[1] == EOS);

    if(!cfg_IsValid(config)) {
        if(hasDefault) {
            output[0] = EOS;
            strcat(output, defaultIfAbsent, size);
        }
        return false;
    }

    new error = JSON_GetString(s_ConfigData[config][E_CONFIG_NODE], field, output, size);
    if(error == 0) {
        return true;
    }

    if(hasDefault) {
        output[0] = EOS;
        strcat(output, defaultIfAbsent, size);
    }
    if(!cfg_HandleGetError(config, field, error, hasDefault, "string")) {
        return false;
    }

    cfg_JSON_SetString(s_ConfigData[config][E_CONFIG_NODE], field, defaultIfAbsent);
    cfg_Save(config);
    return true;
}


stock bool:cfg_SetInt(Config:config, const field[], value)
{
    if(!cfg_IsValid(config) || JSON_SetInt(s_ConfigData[config][E_CONFIG_NODE], field, value) != 0) {
        return false;
    }
    return cfg_Save(config);
}

stock bool:cfg_SetFloat(Config:config, const field[], Float:value)
{
    if(!cfg_IsValid(config) || JSON_SetFloat(s_ConfigData[config][E_CONFIG_NODE], field, value) != 0) {
        return false;
    }
    return cfg_Save(config);
}

stock bool:cfg_SetBool(Config:config, const field[], bool:value)
{
    if(!cfg_IsValid(config) || JSON_SetBool(s_ConfigData[config][E_CONFIG_NODE], field, value) != 0) {
        return false;
    }
    return cfg_Save(config);
}

stock bool:cfg_SetString(Config:config, const field[], const value[])
{
    if(!cfg_IsValid(config) || cfg_JSON_SetString(s_ConfigData[config][E_CONFIG_NODE], field, value) != 0) {
        return false;
    }
    return cfg_Save(config);
}


// copia el array `field` en un nodo nuevo, que hay que liberar con JSON_Cleanup. false si no existe o no es un array.
static stock bool:cfg_ExtractArray(Config:config, const field[], &Node:array)
{
    if(JSON_GetArray(s_ConfigData[config][E_CONFIG_NODE], field, array) != 0) {
        return false;
    }

    if(JSON_NodeType(array) != JSON_NODE_ARRAY) {
        JSON_Cleanup(array);
        return false;
    }
    return true;
}

stock cfg_GetArrayLength(Config:config, const field[])
{
    new Node:array, length;
    if(!cfg_IsValid(config) || !cfg_ExtractArray(config, field, array)) {
        return -1;
    }

    if(JSON_ArrayLength(array, length) != 0) {
        length = -1;
    }
    JSON_Cleanup(array);
    return length;
}

stock bool:cfg_GetArrayString(Config:config, const field[], index, output[], const size = sizeof(output))
{
    output[0] = EOS;

    new Node:array, Node:element, length, bool:ok;
    if(index < 0 || !cfg_IsValid(config) || !cfg_ExtractArray(config, field, array)) {
        return false;
    }

    if(JSON_ArrayLength(array, length) == 0 && index < length && JSON_ArrayObject(array, index, element) == 0) {
        ok = (JSON_NodeType(element) == JSON_NODE_STRING && JSON_GetNodeString(element, output, size) == 0);
        JSON_Cleanup(element);
    }
    JSON_Cleanup(array);

    if(!ok) {
        output[0] = EOS;
    }
    return ok;
}

stock bool:cfg_ClearArray(Config:config, const field[], bool:save = true)
{
    if(!cfg_IsValid(config)) {
        return false;
    }

    // JSON_SetArray copia el nodo: el temporal se libera aca
    new Node:array = JSON_Array(), error = JSON_SetArray(s_ConfigData[config][E_CONFIG_NODE], field, array);
    JSON_Cleanup(array);

    if(error != 0) {
        return false;
    }
    return save ? cfg_Save(config) : true;
}

stock bool:cfg_AppendArrayString(Config:config, const field[], const value[], bool:save = true)
{
    if(!cfg_IsValid(config)) {
        return false;
    }

    if(!cfg_HasField(config, field)) {
        if(!cfg_ClearArray(config, field, false)) {
            return false;
        }
    }
    else if(cfg_GetFieldType(config, field) != CFG_TYPE_ARRAY) {
        return false;
    }

    // JSON_ArrayAppend copia el nodo: el temporal se libera aca
    new Node:element = JSON_String(value), error = JSON_ArrayAppend(s_ConfigData[config][E_CONFIG_NODE], field, element);
    JSON_Cleanup(element);

    if(error != 0) {
        return false;
    }
    return save ? cfg_Save(config) : true;
}


/*
    Callback de recarga
*/

// despues de un reload: llama al callback del archivo y despues al de cada sub-configuracion abierta, sin repetir nombres
static stock cfg_RunCallbacks(Config:root)
{
    new
        Config:configs[MAX_CONFIG_FILES],
        count,
        called[CFG_MAX_RELOAD_CALLBACKS][CFG_MAX_CALLBACK],
        calledCount,
        callback[CFG_MAX_CALLBACK],
        fullName[CFG_MAX_FULL_NAME],
        bool:repeated
    ;

    // la lista se arma antes: un callback puede abrir o cerrar configuraciones
    configs[count++] = root;
    for(new Config:i; i < Config:MAX_CONFIG_FILES; i++) {
        if(i != root && s_ConfigData[i][E_CONFIG_VALID] && cfg_GetRoot(i) == root) {
            configs[count++] = i;
        }
    }

    for(new i; i < count; i++) {
        if(!cfg_GetCallback(configs[i], callback)) {
            continue;
        }

        repeated = false;
        for(new j; j < calledCount; j++) {
            if(!strcmp(called[j], callback)) {
                repeated = true;
                break;
            }
        }
        if(repeated) {
            continue;
        }

        cfg_GetFullName(configs[i], fullName);
        if(funcidx(callback) == -1) {
            printf("[easyConfig] %s: el callback \"%s\" no es una funcion publica de este script", fullName, callback);
            continue;
        }

        if(calledCount == CFG_MAX_RELOAD_CALLBACKS) {
            printf("[easyConfig] %s: no se llama \"%s\", se alcanzo CFG_MAX_RELOAD_CALLBACKS", fullName, callback);
            continue;
        }
        format(called[calledCount++], CFG_MAX_CALLBACK, "%s", callback);

        CallLocalFunction(callback, "");
    }
}

stock bool:cfg_GetCallback(Config:config, output[], const size = sizeof(output))
{
    output[0] = EOS;

    new Node:internal, bool:ok;
    if(!cfg_IsValid(config) || JSON_GetObject(s_ConfigData[config][E_CONFIG_NODE], CFG_INTERNAL_FIELD, internal) != 0) {
        return false;
    }

    if(JSON_NodeType(internal) == JSON_NODE_OBJECT) {
        ok = (JSON_GetString(internal, "callback", output, size) == 0 && output[0] != EOS);
    }
    JSON_Cleanup(internal);

    if(!ok) {
        output[0] = EOS;
    }
    return ok;
}

stock bool:cfg_SetCallback(Config:config, const callback[])
{
    if(!cfg_IsValid(config)) {
        return false;
    }

    // si "_EASYCONFIG" esta abierto como sub-configuracion (por ejemplo, en el editor) se escribe ahi,
    // porque al guardarse pisaria lo que se escriba en este nodo
    new Config:internalConfig = cfg_FindByName(CFG_INTERNAL_FIELD, config);
    if(internalConfig != INVALID_CONFIG) {
        return cfg_SetString(internalConfig, "callback", callback);
    }

    new Node:internal, Node:node = s_ConfigData[config][E_CONFIG_NODE];
    if(JSON_GetObject(node, CFG_INTERNAL_FIELD, internal) != 0) {
        internal = JSON_Object();
    }
    else if(JSON_NodeType(internal) != JSON_NODE_OBJECT) {
        new fullName[CFG_MAX_FULL_NAME];
        cfg_GetFullName(config, fullName);
        printf("[easyConfig] %s: \"" CFG_INTERNAL_FIELD "\" no es un objeto, no se escribe el callback", fullName);
        JSON_Cleanup(internal);
        return false;
    }

    // JSON_SetObject copia el nodo: el temporal se libera aca
    cfg_JSON_SetString(internal, "callback", callback);
    new error = JSON_SetObject(node, CFG_INTERNAL_FIELD, internal);
    JSON_Cleanup(internal);

    if(error != 0) {
        return false;
    }
    return cfg_Save(config);
}
