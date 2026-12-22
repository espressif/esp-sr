import os

from esp_docs.conf_docs import *  # noqa: F403,F401

from prepare_published_paths import prepare_published_paths

# RST keeps published esp-sr paths; create them here so :project_file: checks pass.
prepare_published_paths()

languages = ['en', 'zh_CN']
# One manual covers every chip. An empty list hides the target dropdown;
# chip-specific tables are headings in the page, not separate builds.
idf_targets = []


def _combined_docs_titles(app, config):
    """Page title when build-docs is run without -t (target name 'generic')."""
    titles = dict(config.idf_target_title_dict or {})
    for key in (None, "", "generic"):
        titles[key] = "ESP-SR"
    config.idf_target_title_dict = titles


user_setup_callback = _combined_docs_titles

extensions += ['sphinx_copybutton',
               'sphinxcontrib.wavedrom',
               ]

# link roles config
github_repo = 'espressif/esp-sr'

# context used by sphinx_idf_theme
html_context['github_user'] = 'espressif'
html_context['github_repo'] = 'esp-sr'

html_static_path = ['../_static']

# Extra options required by sphinx_idf_theme
project_slug = 'esp-sr'

# Contains info used for constructing target and version selector
# Can also be hosted externally, see esp-idf for example
versions_url = './_static/docs_version.js'

# Final PDF filename will contains target and version
pdf_file_prefix = u'esp-sr'

# add Tracking id for Google Analytics

google_analytics_id = 'G-LCZ2R2P0F4'

# Load static HTML page redirects from docs/page_redirects.txt
html_redirect_pages = []
with open(os.path.join(os.path.dirname(__file__), 'page_redirects.txt'), encoding='utf-8') as f:
    for line in f:
        line = line.strip()
        if not line or line.startswith('#'):
            continue
        page_old, page_new = line.split()
        html_redirect_pages.append((page_old, page_new))
