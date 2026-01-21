# Clé pour XORé
KEY = 0x26

# Ouvrir et lire la lib
with open("lib/libshared.so", "rb") as f:
    original_bytes = f.read()

# On applique le XOR à chaque octet
encrypted_bytes = bytearray()
for byte in original_bytes:
    encrypted_bytes.append(byte ^ KEY)

# On ajouter la lib à la fin de l'exécutable
with open("isos_loader", "ab") as f:
    f.write(encrypted_bytes)

print("The encrypted libshared was appended to the isos_loader")
