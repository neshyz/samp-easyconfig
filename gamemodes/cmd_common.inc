/*
    Funciones compartidas por los comandos RCON (cmd_rcon.inc) y los dialogos (cmd_dialogs.inc).

    Las configuraciones se nombran con una ruta: "archivo" o "archivo.clave.clave" para sub-configuraciones.
*/

// los formatos de sscanf repiten estos tamanios a mano (s[128], s[64], ...): sscanf 2.8.3 no soporta s[*]
#define CMD_MAX_PATH    (128)
#define CMD_MAX_FIELD   (64)
#define CMD_MAX_VALUE   (256)

// "int", "float", "bool" o "string". CFG_TYPE_NONE si no es ninguno.
stock CFG_TYPE:Cmd_ParseType(const type[])
{
    if(!strcmp(type, "int", true))      return CFG_TYPE_INT;
    if(!strcmp(type, "float", true))    return CFG_TYPE_FLOAT;
    if(!strcmp(type, "bool", true))     return CFG_TYPE_BOOL;
    if(!strcmp(type, "string", true))   return CFG_TYPE_STRING;
    return CFG_TYPE_NONE;
}

stock Cmd_TypeName(CFG_TYPE:type, output[], const size = sizeof(output))
{
    static const names[CFG_TYPE][] = {"-", "int", "float", "bool", "string", "objeto", "array", "null"};

    output[0] = EOS;
    strcat(output, names[type], size);
}

// "true"/"1" o "false"/"0"
stock bool:Cmd_ParseBool(const value[], &bool:output)
{
    if(!strcmp(value, "true", true) || !strcmp(value, "1")) {
        output = true;
        return true;
    }
    if(!strcmp(value, "false", true) || !strcmp(value, "0")) {
        output = false;
        return true;
    }
    return false;
}

// true si `value` se puede escribir como `type`
stock bool:Cmd_IsValidValue(CFG_TYPE:type, const value[])
{
    new intValue, Float:floatValue, bool:boolValue;

    switch(type) {
        case CFG_TYPE_INT:      return !sscanf(value, "i", intValue);
        case CFG_TYPE_FLOAT:    return !sscanf(value, "f", floatValue);
        case CFG_TYPE_BOOL:     return Cmd_ParseBool(value, boolValue);
        case CFG_TYPE_STRING:   return true;
    }
    return false;
}

// escribe un valor escrito como texto. false si no es valido para `type` o si no se pudo guardar.
stock bool:Cmd_SetValue(Config:config, const field[], CFG_TYPE:type, const value[])
{
    if(!Cmd_IsValidValue(type, value)) {
        return false;
    }

    new intValue, Float:floatValue, bool:boolValue;
    switch(type) {
        case CFG_TYPE_INT: {
            sscanf(value, "i", intValue);
            return cfg_SetInt(config, field, intValue);
        }
        case CFG_TYPE_FLOAT: {
            sscanf(value, "f", floatValue);
            return cfg_SetFloat(config, field, floatValue);
        }
        case CFG_TYPE_BOOL: {
            Cmd_ParseBool(value, boolValue);
            return cfg_SetBool(config, field, boolValue);
        }
        case CFG_TYPE_STRING: {
            return cfg_SetString(config, field, value);
        }
    }
    return false;
}

// valor de un campo como texto, para mostrarlo. los floats sin ceros de mas ("50.5", no "50.500000").
stock Cmd_FormatValue(Config:config, const field[], output[], const size = sizeof(output))
{
    switch(cfg_GetFieldType(config, field)) {
        case CFG_TYPE_INT: {
            new value;
            cfg_GetInt(config, field, value);
            format(output, size, "%d", value);
        }
        case CFG_TYPE_FLOAT: {
            new Float:value, len;
            cfg_GetFloat(config, field, value);
            format(output, size, "%f", value);

            // se borran los ceros del final, dejando al menos un decimal
            len = strlen(output);
            while(len > 2 && output[len - 1] == '0' && output[len - 2] != '.') {
                output[--len] = EOS;
            }
        }
        case CFG_TYPE_BOOL: {
            new bool:value;
            cfg_GetBool(config, field, value);
            format(output, size, value ? ("true") : ("false"));
        }
        case CFG_TYPE_STRING: {
            cfg_GetString(config, field, output, .size = size);
        }
        case CFG_TYPE_OBJECT: {
            new Config:child;
            if(cfg_GetNode(config, field, child, false)) {
                format(output, size, "{%d campos}", cfg_GetFieldCount(child));
            } else {
                format(output, size, "{...}");
            }
        }
        case CFG_TYPE_ARRAY:    format(output, size, "[...]");
        case CFG_TYPE_NULL:     format(output, size, "null");
        default:                output[0] = EOS;
    }
}

// abre la configuracion de una ruta "archivo.clave.clave". con create = false no crea nada que no exista.
// con quiet = true no imprime por que fallo.
stock Config:Cmd_ResolvePath(const path[], bool:create, bool:quiet = false)
{
    new part[MAX_CONFIG_FILE_NAME], file[CMD_MAX_PATH], start, end, len = strlen(path), Config:config = INVALID_CONFIG;

    do {
        end = strfind(path, ".", false, start);
        if(end == -1) {
            end = len;
        }

        if(end - start <= 0 || end - start >= MAX_CONFIG_FILE_NAME) {
            if(!quiet) printf("[cmd] ruta invalida \"%s\": cada parte tiene entre 1 y %d caracteres", path, MAX_CONFIG_FILE_NAME - 1);
            return INVALID_CONFIG;
        }
        strmid(part, path, start, end);

        if(config == INVALID_CONFIG) {
            format(file, sizeof(file), CFG_DIRECTORY "%s" CFG_EXTENSION, part);
            if(!create && !fexist(file)) {
                if(!quiet) printf("[cmd] no existe el archivo \"%s\"", file);
                return INVALID_CONFIG;
            }

            config = cfg_File(part);
            if(config == INVALID_CONFIG) {
                return INVALID_CONFIG;
            }
        }
        else {
            // se mira el tipo antes, para que cfg_GetNode no imprima su error por un campo que es un valor
            new CFG_TYPE:type = cfg_GetFieldType(config, part);
            if(type != CFG_TYPE_NONE && type != CFG_TYPE_OBJECT) {
                if(!quiet) printf("[cmd] \"%s\" no es un objeto", part);
                return INVALID_CONFIG;
            }

            if(!cfg_GetNode(config, part, config, create)) {
                if(!quiet) printf("[cmd] \"%s\" no existe", part);
                return INVALID_CONFIG;
            }
        }

        start = end + 1;
    } while(start < len);

    return config;
}

// nombre completo de una configuracion abierta, como en las rutas ("archivo.clave")
stock Cmd_GetFullName(Config:config, output[], const size = sizeof(output))
{
    new name[MAX_CONFIG_FILE_NAME], Config:parent = cfg_GetParent(config);

    if(parent != INVALID_CONFIG) {
        Cmd_GetFullName(parent, output, size);
        strcat(output, ".", size);
    } else {
        output[0] = EOS;
    }

    cfg_GetName(config, name);
    strcat(output, name, size);
}
