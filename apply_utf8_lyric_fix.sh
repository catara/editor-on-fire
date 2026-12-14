#!/usr/bin/env bash
set -euo pipefail

TARGET_FILE="src/lc_import.c"

if [[ ! -f "$TARGET_FILE" ]]; then
    echo "Error: $TARGET_FILE not found."
    exit 1
fi

cp "$TARGET_FILE" "${TARGET_FILE}.bak"

python3 - << 'EOF'
import sys

path = "src/lc_import.c"
with open(path, "r", encoding="utf-8", errors="surrogateescape") as f:
    content = f.read()

if "eof_sanitize_utf8_lyrics" in content:
    print("Patch already applied!")
    sys.exit(0)

sanitizer_code = """static void eof_sanitize_utf8_lyrics(char *str)
{
\tunsigned char *src;
\tunsigned char *dst;

\tif(!str)
\t\treturn;

\tsrc = (unsigned char *)str;
\tdst = (unsigned char *)str;

\t/* Strip UTF-8 BOM (EF BB BF) if present */
\tif(src[0] == 0xEF && src[1] == 0xBB && src[2] == 0xBF)
\t{
\t\tsrc += 3;
\t}

\twhile(*src)
\t{
\t\t/* 3-byte UTF-8 punctuation (E2 80 XX) */
\t\tif(src[0] == 0xE2 && src[1] == 0x80 && src[2] != '\\0')
\t\t{
\t\t\tswitch(src[2])
\t\t\t{
\t\t\t\tcase 0x98: /* Left single quote */
\t\t\t\tcase 0x99: /* Right single quote / smart apostrophe */
\t\t\t\tcase 0x9A: /* Single low-9 quote */
\t\t\t\t\t*dst++ = '\\'';
\t\t\t\t\tsrc += 3;
\t\t\t\t\tcontinue;
\t\t\t\tcase 0x9C: /* Left double quote */
\t\t\t\tcase 0x9D: /* Right double quote */
\t\t\t\tcase 0x9E: /* Double low-9 quote */
\t\t\t\t\t*dst++ = '"';
\t\t\t\t\tsrc += 3;
\t\t\t\t\tcontinue;
\t\t\t\tcase 0x93: /* En dash */
\t\t\t\tcase 0x94: /* Em dash */
\t\t\t\t\t*dst++ = '-';
\t\t\t\t\tsrc += 3;
\t\t\t\t\tcontinue;
\t\t\t\tcase 0xA6: /* Horizontal ellipsis */
\t\t\t\t\t*dst++ = '.';
\t\t\t\t\t*dst++ = '.';
\t\t\t\t\t*dst++ = '.';
\t\t\t\t\tsrc += 3;
\t\t\t\t\tcontinue;
\t\t\t}
\t\t}
\t\t/* 2-byte UTF-8 NBSP (C2 A0) */
\t\telse if(src[0] == 0xC2 && src[1] == 0xA0)
\t\t{
\t\t\t*dst++ = ' ';
\t\t\tsrc += 2;
\t\t\tcontinue;
\t\t}
\t\t/* 2-byte UTF-8 Latin-1 Supplement (C3 XX) for Rocksmith XML compatibility */
\t\telse if(src[0] == 0xC3 && src[1] != '\\0')
\t\t{
\t\t\tchar rep = 0;
\t\t\tswitch(src[1])
\t\t\t{
\t\t\t\tcase 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85: rep = 'A'; break;
\t\t\t\tcase 0x87: rep = 'C'; break;
\t\t\t\tcase 0x88: case 0x89: case 0x8A: case 0x8B: rep = 'E'; break;
\t\t\t\tcase 0x8C: case 0x8D: case 0x8E: case 0x8F: rep = 'I'; break;
\t\t\t\tcase 0x91: rep = 'N'; break;
\t\t\t\tcase 0x92: case 0x93: case 0x94: case 0x95: case 0x96: case 0x98: rep = 'O'; break;
\t\t\t\tcase 0x99: case 0x9A: case 0x9B: case 0x9C: rep = 'U'; break;
\t\t\t\tcase 0x9D: rep = 'Y'; break;
\t\t\t\tcase 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5: rep = 'a'; break;
\t\t\t\tcase 0xA7: rep = 'c'; break;
\t\t\t\tcase 0xA8: case 0xA9: case 0xAA: case 0xAB: rep = 'e'; break;
\t\t\t\tcase 0xAC: case 0xAD: case 0xAE: case 0xAF: rep = 'i'; break;
\t\t\t\tcase 0xB1: rep = 'n'; break;
\t\t\t\tcase 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6: case 0xB8: rep = 'o'; break;
\t\t\t\tcase 0xB9: case 0xBA: case 0xBB: case 0xBC: rep = 'u'; break;
\t\t\t\tcase 0xBD: case 0xBF: rep = 'y'; break;
\t\t\t}
\t\t\tif(rep)
\t\t\t{
\t\t\t\t*dst++ = rep;
\t\t\t\tsrc += 2;
\t\t\t\tcontinue;
\t\t\t}
\t\t}
\t\t*dst++ = *src++;
\t}
\t*dst = '\\0';
}

"""

target_line = "(void) strncpy(temp->text, curpiece->lyric, sizeof(temp->text) - 1);"
if target_line not in content:
    print("Error: Could not find strncpy line in src/lc_import.c")
    sys.exit(1)

# Insert helper right before the function containing EOF_TRANSFER_FROM_LC
func_anchor = "int EOF_TRANSFER_FROM_LC("
func_idx = content.find(func_anchor)
if func_idx == -1:
    func_anchor = "EOF_TRANSFER_FROM_LC("
    func_idx = content.find(func_anchor)
    func_idx = content.rfind("\n", 0, func_idx) + 1

content = content[:func_idx] + sanitizer_code + content[func_idx:]

# Hook sanitizer right after strncpy
replacement = target_line + "\n\t\t\t\ttemp->text[sizeof(temp->text) - 1] = '\\0';\n\t\t\t\teof_sanitize_utf8_lyrics(temp->text);"
content = content.replace(target_line, replacement, 1)

with open(path, "w", encoding="utf-8", errors="surrogateescape") as f:
    f.write(content)

print("Successfully patched src/lc_import.c!")
EOF

git diff "$TARGET_FILE"
chmod +x ./build_eof_cocoa.sh
./build_eof_cocoa.sh
