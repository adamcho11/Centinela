# Pruebas

## Tests estáticos

Requisitos:

```bash
brew install arduino-cli cppcheck clang-format
```

### 1. Formato

```bash
clang-format -i centinela/*.ino centinela/*.h centinela/*.cpp centinela/core/*.h
```

### 2. Análisis estático

```bash
cppcheck --enable=all --std=c++11 --language=c++ \
  --suppress=unusedFunction \
  --suppress=unusedStructMember \
  --suppress=missingIncludeSystem \
  centinela/*.ino centinela/*.cpp centinela/core/*.h
```

### 3. Compilación

```bash
arduino-cli compile --fqbn esp32:esp32:esp32cam centinela
```

## Tests dinámicos

- Scripts con `curl` en `tests/`.
- Colección de Postman en `tests/centinela-vigia.postman_collection.json`.
- Pruebas manuales de hardware.
