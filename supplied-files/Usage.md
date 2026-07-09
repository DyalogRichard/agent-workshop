# Usage

This utility creates CycloneDX 1.7 SBOM files (JSON format) and third-party
licence files (docx format) from corresponding .txt files with content as
described here.

Component dependencies can be recorded. The CycloneDX file records components
and their *dependencies* (the components within them or used by them), whereas
the source file records each component’s *dependants*. This inversion means the
source file more closely matches the inventories (most notably, variations of
[this one](https://wiki.bramley.dyalog.com/index.php/21.0_third-party_licences))
because the emphasis there is on the 3rd party content we use and the Dyalog
components which need to be changed when the libraries are updated.

## Delivery of generated files

The generated files are committed into the svn/docs/licences and svn/docs/sbom
directories of the dyalog SVN repository.

## Input files

### Database

The text file consists of lines of plain text. Line endings are significant,
but arbitrarily long logical lines can be created by placing `\` at the end of
a line in the file to indicate that the following line is logically joined to
it. No whitespace is added between the joined lines.

Logical lines that are entirely blank or contain # in the first non-space
character are ignored.

The file contains definitions of 0 or more components. These can be divided
into numbered sections - when the components are sorted, they are grouped
within these sections. The sections are identified as:

`%` _`section-number`_

The first component after sorting is the root component. It is recommended to
define the root component, and only the root component, in section 0 and all
other components in positive-numbered sections.

Each component is defined as:

`>` _`optional-qualifier`_ _`component-ID`_

followed, in any order, by lines of the following form:

_`keyword`_ _`optional-qualifier`_ `:` _`value`_

_`optional-qualifier`_ may be specified to indicate that the definition is
platform-specific. It takes the form

`[` _`platform-codes`_ `]`

_`platform-codes`_ consists of one or more upper-case letters and the definition
will only be processed if either (a) one of the platform-codes matches the
platform code specified on the command-line (using the -D option), or (b) no
platform code was specified on the command-line. If the definition is not
processed it is skipped with no other validation.

_`component-ID`_ is used to reference one component from another. Each ID must
be unique and contain only uppercase characters, lowercase characters, digits,
hyphens and underscores. The IDs appear in the output file.

The keyword values are optional except as noted. Keyword values may only be
specified once per component. A keyword defined with a value which is empty
is equivalent to no defintion at all.

The keywords and the meanings of their values are asfollows:

`type` (required) - one of A, L, D or F, to indicate whether the component is
an application, library, data or file, respectively.

`publisher` - the name of the publisher of the component.

`name` (required) - the name of the component.

`sort-as` - alternate to name, used for sorting.

`version` - free-format text specifying the version number of the component.

`description` - free-format text describing the component.

`licence-text` - free-format text describing the licence. Use only when an
official licence ID is not available.

`licence-id` - a licence ID from those defined
[here](https://spdx.org/licenses/). Common ones are: `BSD-3-Clause`, `MIT` and
`LGPL-3.0-or-later`.

`licence-expression` - an expression consisting of a combinations of licence
IDs. Example: `BSD-3-Clause WITH PCRE2-exception`

_Only one of `licence-text`, `licence-id` or `licence-expression` should be
specified_

`licence-url` - the URL of the full licence text; valid only when used with
`licence-text`.

`licence-file` - name of text file containing licence text, specified iff the
component should appear in the 3rd-party licence document. The special name `*`
indicates that the filename is to be automatically derived from `licence-id`
or `licence-expression` (whitespace characters are replaced by `-` and `.md` is
appended). 

`copyright` - free-format copyright text; when available, extracted from the
licence text.

`cpe`: the Common Platform Enumeration used for security notice monitoring.
These can be looked up [here](https://nvd.nist.gov/products/cpe/search).

`purl`: the package URL. These can be obtained by Claude (tell it "They have to
be correct and verified, not simply generated algorithmically").

`notices`: the URL of an alternative or supplemental source of security
notices.

`website`: the website associated with the component.

`used-by`: a comma-separated list of component-IDs for components which use
this one.

### Licence files

Licence files contain licence texts (mostly, "boilerplate") defined using
Markdown text.  The special substitution sequence `__COPYRIGHT__` (if present)
is replaced with the copyright message defined for the component which uses
that licence.

## Building

The `make` command will, using the supplied makefile, build the binaries and
then use those to build the SBOM and Word files explicitly listed in the
makefile.

## Command-line arguments

`Usage: sbom [-D PLATFORM-CODE] [OPTION]... INPUTFILE.txt`

* To create an SBOM file:
    * use the option `-t sbom` (although this is not explicitly required;
      this is the default)
    * use the option `-o OUTPUTFILE.json` to write the output to a file rather
      than stdout
    * use the option `-T TIMESTAMP` to specify alternate text for the file
      timestamp, rather than the current date and time. Must be ISO 8601
      format to be valid (not enforced).
    * use the option `-U UUID` to specify an alternate text for the serial
      number UUID rather than have one generated automatically. Must be RFC
      9562 format to be valid (not enforced).

* To create a 3rd-party licences file:
    * use the option `-t licences`
    * use the option `-l DIRECTORY` to specify the location of the licence
      files, if not `.`
    * use the option `-p PREAMBLE.md` to add a preamble to the output, if
      required. If a line within this file contains exactly `__TOC__` it will
      be replaced with a list of the components.
    * use the option `-o OUTPUTFILE.md` to write the output to a file rather
      than stdout
    * The output markdown file can be converted to Word .docx format using the
      command `pandoc -f markdown -t docx OUTPUTFILE.md -o WORDFILE.docx`

* To create a simple hierarchical list of components:
    * use the option `-t hierarchy`

* To export the database in CSV format:
    * use the option `-t csv`

* To get a usage message and exit:
    * Use the option `-h`
